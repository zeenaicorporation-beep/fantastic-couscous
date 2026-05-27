import * as THREE from 'three';

// --- Configuração da cena ---
const scene = new THREE.Scene();
scene.background = new THREE.Color(0x87CEEB);
scene.fog = new THREE.Fog(0x87CEEB, 30, 60);

const camera = new THREE.PerspectiveCamera(75, window.innerWidth / window.innerHeight, 0.1, 1000);
camera.position.set(0, 5, 10);
camera.lookAt(0, 0, 0);

const renderer = new THREE.WebGLRenderer({ antialias: true });
renderer.setSize(window.innerWidth, window.innerHeight);
renderer.shadowMap.enabled = true;
document.body.appendChild(renderer.domElement);

// --- Luzes ---
const luzAmbiente = new THREE.AmbientLight(0x404040);
scene.add(luzAmbiente);
const luzDir = new THREE.DirectionalLight(0xffffff, 1);
luzDir.position.set(10, 20, 5);
luzDir.castShadow = true;
luzDir.receiveShadow = true;
scene.add(luzDir);
const luzChao = new THREE.PointLight(0x8866ff, 0.5);
luzChao.position.set(0, 2, 0);
scene.add(luzChao);

// --- Chão (grid) ---
const gridHelper = new THREE.GridHelper(40, 20, 0x888888, 0xcccccc);
gridHelper.position.y = -0.5;
scene.add(gridHelper);
const planeMat = new THREE.MeshStandardMaterial({ color: 0x8B5A2B, roughness: 0.8, metalness: 0.2 });
const ground = new THREE.Mesh(new THREE.PlaneGeometry(40, 40), planeMat);
ground.rotation.x = -Math.PI / 2;
ground.position.y = -0.5;
ground.receiveShadow = true;
scene.add(ground);

// --- Avatar (jogador) ---
const avatarGeo = new THREE.BoxGeometry(0.8, 0.8, 0.8);
const avatarMat = new THREE.MeshStandardMaterial({ color: 0x3399ff });
const avatar = new THREE.Mesh(avatarGeo, avatarMat);
avatar.castShadow = true;
avatar.receiveShadow = true;
scene.add(avatar);
let avatarPos = { x: 0, z: 0 };
avatar.position.set(0, 0, 0);

// --- Listas de objetos do mundo ---
let npcs = [];      // { mesh, tipo, id, missaoId }
let blocos = [];    // { mesh, pos }
let itens = [];     // { mesh, tipo, coletado }

// --- Estado do jogo ---
let editMode = false;
let missaoAtual = 0;
let temMaca = false;
let nomeMundo = "meu_mundo";
let socket = null;

// --- WebSocket para multiplayer ---
function conectarMultiplayer() {
    socket = new WebSocket('ws://localhost:3000');
    socket.onopen = () => console.log('Conectado ao servidor');
    socket.onmessage = (e) => {
        const data = JSON.parse(e.data);
        if (data.tipo === 'atualizar') {
            // desenha outros jogadores (simplificado)
            // para cada jogador, criar/esconder cubos
        }
    };
    socket.onclose = () => setTimeout(conectarMultiplayer, 3000);
}
conectarMultiplayer();

// --- Funções de salvamento/carregamento ---
async function salvarMundo(nome) {
    const dados = {
        npcs: npcs.map(n => ({ pos: { x: n.mesh.position.x, z: n.mesh.position.z }, tipo: n.tipo })),
        blocos: blocos.map(b => ({ x: b.mesh.position.x, z: b.mesh.position.z })),
        missaoAtual,
        temMaca,
        avatarPos: { x: avatar.position.x, z: avatar.position.z }
    };
    await fetch('/salvar', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ nome, dados })
    });
    alert('Mundo salvo!');
}

async function carregarMundo(nome) {
    const res = await fetch(`/carregar/${nome}`);
    const dados = await res.json();
    if (dados.erro) return alert('Mundo não encontrado');
    // limpar mundo atual
    npcs.forEach(n => scene.remove(n.mesh));
    blocos.forEach(b => scene.remove(b.mesh));
    npcs = [];
    blocos = [];
    // recriar npcs
    for (let n of dados.npcs) {
        criarNPC(n.pos.x, n.pos.z, n.tipo);
    }
    // recriar blocos
    for (let b of dados.blocos) {
        criarBloco(b.x, b.z);
    }
    missaoAtual = dados.missaoAtual || 0;
    temMaca = dados.temMaca || false;
    avatar.position.set(dados.avatarPos.x, 0, dados.avatarPos.z);
    avatarPos = { x: dados.avatarPos.x, z: dados.avatarPos.z };
    atualizarMissaoUI();
}

// --- Criar objetos ---
function criarNPC(x, z, tipo = "druida") {
    const geo = new THREE.BoxGeometry(0.8, 0.8, 0.8);
    const mat = new THREE.MeshStandardMaterial({ color: 0x44aa44 });
    const npcMesh = new THREE.Mesh(geo, mat);
    npcMesh.position.set(x, 0, z);
    npcMesh.castShadow = true;
    scene.add(npcMesh);
    npcs.push({ mesh: npcMesh, tipo, id: Date.now() + Math.random() });
    return npcMesh;
}

function criarBloco(x, z) {
    const geo = new THREE.BoxGeometry(0.8, 0.8, 0.8);
    const mat = new THREE.MeshStandardMaterial({ color: 0xaa8866 });
    const bloco = new THREE.Mesh(geo, mat);
    bloco.position.set(x, 0, z);
    bloco.castShadow = true;
    scene.add(bloco);
    blocos.push({ mesh: bloco, pos: { x, z } });
    return bloco;
}

function criarMaca(x, z) {
    const geo = new THREE.SphereGeometry(0.3, 16, 16);
    const mat = new THREE.MeshStandardMaterial({ color: 0xff3333 });
    const maca = new THREE.Mesh(geo, mat);
    maca.position.set(x, 0.2, z);
    scene.add(maca);
    itens.push({ mesh: maca, tipo: 'maca', coletado: false });
    return maca;
}

// --- Colisão e interação ---
function distancia(p1, p2) {
    const dx = p1.x - p2.x;
    const dz = p1.z - p2.z;
    return Math.sqrt(dx*dx + dz*dz);
}

function atualizarInteracoes() {
    // Verifica NPCs
    for (let npc of npcs) {
        if (distancia(avatarPos, { x: npc.mesh.position.x, z: npc.mesh.position.z }) < 1.2) {
            if (missaoAtual === 0) {
                document.getElementById('missao-texto').innerHTML = "Druida: 'Pegue a maçã vermelha!'";
                missaoAtual = 1;
                // criar maçã se não existir
                if (itens.length === 0) criarMaca(5, 3);
            } else if (missaoAtual === 2 && temMaca) {
                document.getElementById('missao-texto').innerHTML = "Druida: 'Obrigado! Missão concluída!'";
                missaoAtual = 3;
                alert('Você completou a missão!');
            } else if (missaoAtual === 2 && !temMaca) {
                document.getElementById('missao-texto').innerHTML = "Druida: 'Você ainda não pegou a maçã!'";
            }
            break;
        }
    }
    // Verifica itens (maçã)
    for (let i=0; i<itens.length; i++) {
        const item = itens[i];
        if (!item.coletado && distancia(avatarPos, { x: item.mesh.position.x, z: item.mesh.position.z }) < 0.8) {
            if (missaoAtual === 1 && item.tipo === 'maca') {
                item.coletado = true;
                scene.remove(item.mesh);
                temMaca = true;
                document.getElementById('missao-texto').innerHTML = "Você pegou a maçã! Volte ao druida.";
                missaoAtual = 2;
            }
            break;
        }
    }
}

// --- Movimento e controles ---
const teclas = { w: false, s: false, a: false, d: false };
window.addEventListener('keydown', (e) => {
    const key = e.key.toLowerCase();
    if (key === 'w') teclas.w = true;
    if (key === 's') teclas.s = true;
    if (key === 'a') teclas.a = true;
    if (key === 'd') teclas.d = true;
    if (key === 'e') {
        editMode = !editMode;
        document.getElementById('edit-panel').style.display = editMode ? 'block' : 'none';
    }
    if (editMode) {
        if (key === 'n') {
            // Criar bloco na frente do jogador
            const angulo = camera.getWorldDirection(new THREE.Vector3());
            const dx = Math.sin(avatar.rotation.y) * 1.5;
            const dz = Math.cos(avatar.rotation.y) * 1.5;
            criarBloco(avatarPos.x + dx, avatarPos.z + dz);
        }
        if (key === 'delete') {
            // remover objeto mais próximo
            let menorDist = 2;
            let idx = -1;
            for (let i=0; i<blocos.length; i++) {
                const d = distancia(avatarPos, blocos[i].pos);
                if (d < menorDist) { menorDist = d; idx = i; }
            }
            if (idx !== -1) {
                scene.remove(blocos[idx].mesh);
                blocos.splice(idx,1);
            }
        }
    }
});
window.addEventListener('keyup', (e) => {
    const key = e.key.toLowerCase();
    if (key === 'w') teclas.w = false;
    if (key === 's') teclas.s = false;
    if (key === 'a') teclas.a = false;
    if (key === 'd') teclas.d = false;
});

// Movimento contínuo
let velocidade = 5;
function moverAvatar(delta) {
    let dx = 0, dz = 0;
    if (teclas.w) dz -= 1;
    if (teclas.s) dz += 1;
    if (teclas.a) dx -= 1;
    if (teclas.d) dx += 1;
    if (dx !== 0 || dz !== 0) {
        const len = Math.hypot(dx, dz);
        dx /= len;
        dz /= len;
        avatarPos.x += dx * velocidade * delta;
        avatarPos.z += dz * velocidade * delta;
        // limites do mundo
        avatarPos.x = Math.min(18, Math.max(-18, avatarPos.x));
        avatarPos.z = Math.min(18, Math.max(-18, avatarPos.z));
        avatar.position.set(avatarPos.x, 0, avatarPos.z);
        // câmera segue
        camera.position.x = avatarPos.x;
        camera.position.z = avatarPos.z + 5;
        camera.position.y = 4;
        camera.lookAt(avatarPos.x, 0, avatarPos.z);
        // enviar posição via WebSocket
        if (socket && socket.readyState === WebSocket.OPEN) {
            socket.send(JSON.stringify({ tipo: 'posicao', x: avatarPos.x, z: avatarPos.z }));
        }
    }
}

// --- UI do editor ---
document.getElementById('btn-npc').onclick = () => {
    criarNPC(avatarPos.x + 1, avatarPos.z + 1, 'druida');
};
document.getElementById('btn-bloco').onclick = () => {
    criarBloco(avatarPos.x + 1, avatarPos.z + 1);
};
document.getElementById('btn-salvar').onclick = () => {
    const nome = document.getElementById('world-name').value;
    salvarMundo(nome);
};
document.getElementById('btn-carregar').onclick = () => {
    const nome = document.getElementById('world-name').value;
    carregarMundo(nome);
};

function atualizarMissaoUI() {
    const texts = ["Fale com o druida", "Pegue a maçã", "Volte ao druida", "Missão completa!"];
    document.getElementById('missao-texto').innerHTML = texts[missaoAtual] || "";
}

// --- Cena inicial padrão ---
criarNPC(2, 2, 'druida');
criarBloco(-2, -1);
criarBloco(-1, -1);
criarBloco(0, -1);
criarMaca(5, 3);

// --- Loop principal ---
let lastTime = performance.now();
function animar() {
    const now = performance.now();
    let delta = Math.min(0.033, (now - lastTime) / 1000);
    lastTime = now;
    moverAvatar(delta);
    atualizarInteracoes();
    renderer.render(scene, camera);
    requestAnimationFrame(animar);
}
animar();

// Ajustar janela
window.addEventListener('resize', () => {
    camera.aspect = window.innerWidth / window.innerHeight;
    camera.updateProjectionMatrix();
    renderer.setSize(window.innerWidth, window.innerHeight);
});