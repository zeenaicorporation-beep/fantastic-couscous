const express = require('express');
const session = require('express-session');
const http = require('http');
const WebSocket = require('ws');
const path = require('path');
const fs = require('fs');
const sqlite3 = require('sqlite3').verbose();
const bcrypt = require('bcrypt');
const multer = require('multer');
const { v4: uuidv4 } = require('uuid');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

// ---------- Configurações ----------
app.use(express.json());
app.use(express.urlencoded({ extended: true }));
app.use(express.static('public'));

// Sessão (use variável de ambiente no Render)
app.use(session({
  secret: process.env.SESSION_SECRET || 'chave_local_dev',
  resave: false,
  saveUninitialized: false,
  cookie: { maxAge: 1000 * 60 * 60 * 24 }
}));

// ---------- Pastas e banco de dados ----------
if (!fs.existsSync('uploads')) fs.mkdirSync('uploads');
if (!fs.existsSync('worlds')) fs.mkdirSync('worlds');

const db = new sqlite3.Database('database.db');
db.run(`
  CREATE TABLE IF NOT EXISTS users (
    id TEXT PRIMARY KEY,
    username TEXT UNIQUE,
    password TEXT,
    foto TEXT,
    created_at TEXT
  )
`);

// ---------- Multer para upload de fotos ----------
const storage = multer.diskStorage({
  destination: (req, file, cb) => cb(null, 'uploads/'),
  filename: (req, file, cb) => {
    const ext = path.extname(file.originalname);
    cb(null, `${req.session.userId}-${Date.now()}${ext}`);
  }
});
const upload = multer({ storage, limits: { fileSize: 2 * 1024 * 1024 } });

// ---------- Rotas de autenticação ----------
app.get('/api/user', (req, res) => {
  if (req.session.userId) {
    db.get('SELECT id, username, foto FROM users WHERE id = ?', [req.session.userId], (err, row) => {
      res.json(row || null);
    });
  } else {
    res.json(null);
  }
});

app.post('/api/registrar', async (req, res) => {
  const { username, password } = req.body;
  if (!username || !password) return res.status(400).json({ erro: 'Preencha todos os campos' });
  const hash = await bcrypt.hash(password, 10);
  const id = uuidv4();
  db.run('INSERT INTO users (id, username, password, foto, created_at) VALUES (?, ?, ?, ?, ?)',
    [id, username, hash, '', new Date().toISOString()], (err) => {
      if (err) return res.status(400).json({ erro: 'Usuário já existe' });
      req.session.userId = id;
      res.json({ ok: true, user: { id, username } });
    });
});

app.post('/api/login', (req, res) => {
  const { username, password } = req.body;
  db.get('SELECT * FROM users WHERE username = ?', [username], async (err, user) => {
    if (!user || !(await bcrypt.compare(password, user.password))) {
      return res.status(401).json({ erro: 'Usuário ou senha inválidos' });
    }
    req.session.userId = user.id;
    res.json({ ok: true, user: { id: user.id, username: user.username, foto: user.foto } });
  });
});

app.post('/api/logout', (req, res) => {
  req.session.destroy();
  res.json({ ok: true });
});

app.post('/api/upload-foto', upload.single('foto'), (req, res) => {
  if (!req.session.userId) return res.status(401).json({ erro: 'Não logado' });
  const fotoPath = `/uploads/${req.file.filename}`;
  db.run('UPDATE users SET foto = ? WHERE id = ?', [fotoPath, req.session.userId], (err) => {
    if (err) return res.status(500).json({ erro: 'Erro ao salvar foto' });
    res.json({ ok: true, foto: fotoPath });
  });
});

// ---------- API de mundos (com criadorId) ----------
app.get('/api/mundos', (req, res) => {
  const files = fs.readdirSync('worlds').filter(f => f.endsWith('.json'));
  const mundos = files.map(f => {
    const nome = f.replace('.json', '');
    const stats = fs.statSync(path.join('worlds', f));
    return { nome, dataModificacao: stats.mtime };
  });
  res.json(mundos);
});

app.post('/api/salvar-mundo', (req, res) => {
  if (!req.session.userId) return res.status(401).json({ erro: 'Não logado' });
  const { nome, dados } = req.body;
  if (!nome) return res.status(400).json({ erro: 'Nome obrigatório' });
  const caminho = path.join('worlds', `${nome}.json`);
  let mundoExistente = {};
  if (fs.existsSync(caminho)) {
    try { mundoExistente = JSON.parse(fs.readFileSync(caminho)); } catch(e) {}
  }
  // Se já existe e o criadorId é diferente do atual, não permite editar (exceto se não tiver criador)
  if (mundoExistente.criadorId && mundoExistente.criadorId !== req.session.userId) {
    return res.status(403).json({ erro: 'Você não é o criador deste mundo' });
  }
  const mundoParaSalvar = {
    ...dados,
    criadorId: mundoExistente.criadorId || req.session.userId,
    criadorNome: mundoExistente.criadorNome || (() => {
      // Obtém nome do criador (pode ser melhor buscar no banco)
      return 'criador';
    })()
  };
  fs.writeFileSync(caminho, JSON.stringify(mundoParaSalvar, null, 2));
  res.json({ ok: true });
});

app.get('/api/carregar-mundo/:nome', (req, res) => {
  const caminho = path.join('worlds', `${req.params.nome}.json`);
  if (fs.existsSync(caminho)) {
    const dados = fs.readFileSync(caminho);
    res.json(JSON.parse(dados));
  } else {
    res.status(404).json({ erro: 'Mundo não encontrado' });
  }
});

// ---------- Status ao vivo (quantos jogadores estão em cada mundo) via WebSocket ----------
const salas = new Map(); // sala -> Set de { ws, userId, username, foto }

wss.on('connection', (ws) => {
  ws.on('message', (msg) => {
    let data;
    try { data = JSON.parse(msg); } catch(e) { return; }
    const { tipo, sala, userId, username, foto, pos, rotacao } = data;
    if (tipo === 'entrar') {
      if (!sala || !userId) return;
      if (!salas.has(sala)) salas.set(sala, new Set());
      const salaSet = salas.get(sala);
      ws.sala = sala;
      ws.userId = userId;
      ws.username = username;
      ws.foto = foto;
      ws.pos = pos || { x: 0, z: 0 };
      ws.rotacao = rotacao || 0;
      salaSet.add(ws);
      // Envia estado inicial para o novo cliente
      const outros = [];
      for (let cliente of salaSet) {
        if (cliente !== ws && cliente.userId) {
          outros.push({
            userId: cliente.userId,
            username: cliente.username,
            foto: cliente.foto,
            pos: cliente.pos,
            rotacao: cliente.rotacao
          });
        }
      }
      ws.send(JSON.stringify({ tipo: 'estado-inicial', jogadores: outros }));
      broadcast(sala, { tipo: 'jogador-entrou', userId, username, foto, pos: ws.pos, rotacao: ws.rotacao }, ws);
    } else if (tipo === 'movimento') {
      if (!ws.sala) return;
      ws.pos = data.pos;
      ws.rotacao = data.rotacao;
      broadcast(ws.sala, { tipo: 'movimento', userId: ws.userId, pos: ws.pos, rotacao: ws.rotacao }, ws);
    } else if (tipo === 'sair') {
      if (ws.sala && salas.has(ws.sala)) {
        salas.get(ws.sala).delete(ws);
        broadcast(ws.sala, { tipo: 'jogador-saiu', userId: ws.userId }, null);
        if (salas.get(ws.sala).size === 0) salas.delete(ws.sala);
      }
    }
  });
  ws.on('close', () => {
    if (ws.sala && salas.has(ws.sala)) {
      salas.get(ws.sala).delete(ws);
      broadcast(ws.sala, { tipo: 'jogador-saiu', userId: ws.userId }, null);
      if (salas.get(ws.sala).size === 0) salas.delete(ws.sala);
    }
  });
});

function broadcast(salaId, mensagem, excluirWs = null) {
  if (!salas.has(salaId)) return;
  for (let cliente of salas.get(salaId)) {
    if (cliente !== excluirWs && cliente.readyState === WebSocket.OPEN) {
      cliente.send(JSON.stringify(mensagem));
    }
  }
}

// API para obter status ao vivo (jogadores ativos por mundo)
app.get('/api/status-ao-vivo', (req, res) => {
  const status = {};
  for (let [sala, clientes] of salas.entries()) {
    const jogadores = [];
    for (let c of clientes) {
      if (c.userId && c.username) {
        jogadores.push({ username: c.username, foto: c.foto });
      }
    }
    if (jogadores.length > 0) {
      status[sala] = {
        total: jogadores.length,
        jogadores
      };
    }
  }
  res.json(status);
});

// ---------- Porta para deploy (Render, Heroku, etc.) ----------
const PORT = process.env.PORT || 3000;
server.listen(PORT, '0.0.0.0', () => {
  console.log(`ONLH World rodando em http://localhost:${PORT}`);
});