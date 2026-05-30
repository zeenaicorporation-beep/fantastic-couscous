# 🚀 ZYAI - Projeto Completo de IA no Google Cloud

## 📁 Estrutura do Projeto

```
zyai-project/
├── README.md                    # Documentação completa
├── cloudbuild.yaml              # Pipeline CI/CD
├── .gitignore                   # Git ignore rules
│
├── app/                         # Aplicação principal
│   ├── main.py                  # API FastAPI completa
│   ├── requirements.txt         # Dependências Python
│   └── Dockerfile               # Containerização
│
├── terraform/                   # Infraestrutura como Código
│   └── main.tf                  # Recursos GCP completos
│
└── scripts/                     # Scripts de automação
    ├── deploy.sh                # Script de implantação
    └── test_api.py              # Script de testes
```

---

## 🎯 Resumo Executivo

### O Que É a ZYAI?

A **ZYAI** é uma plataforma de IA conversacional **production-ready** que roda inteiramente no Google Cloud Platform. Ela utiliza o modelo **Gemini 1.5 Pro** da Google via Vertex AI para processar linguagem natural com contexto massivo (até 2 milhões de tokens).

### Diferenciais

| Característica | Descrição |
|---------------|-----------|
| ✅ **IA Real** | Gemini 1.5 Pro via Vertex AI, não simulação |
| ✅ **Memória Persistente** | Histórico salvo no Firestore |
| ✅ **Escalável** | Cloud Run escala automaticamente |
| ✅ **Analytics** | BigQuery registra todas as interações |
| ✅ **IaC** | Terraform provisiona tudo |
| ✅ **CI/CD** | Cloud Build automatiza deploys |
| ✅ **Monitoramento** | Alertas e dashboards integrados |

---

## 🏗️ Arquitetura

```
┌─────────────┐     ┌──────────────┐     ┌─────────────┐
│   Usuário   │────▶│  Cloud Run   │────▶│  Vertex AI  │
│             │     │  (FastAPI)   │     │  (Gemini)   │
└─────────────┘     └──────────────┘     └─────────────┘
                           │
                           ▼
                    ┌──────────────┐
                    │  Firestore   │
                    │  (Histórico) │
                    └──────────────┘
                           │
                           ▼
                    ┌──────────────┐
                    │   BigQuery   │
                    │  (Analytics) │
                    └──────────────┘
```

### Serviços GCP Utilizados

1. **Vertex AI** - Modelo Gemini 1.5 Pro
2. **Cloud Run** - Backend serverless
3. **Firestore** - Banco de dados NoSQL
4. **BigQuery** - Data warehouse
5. **Artifact Registry** - Repositório Docker
6. **Secret Manager** - Gestão de secrets
7. **Cloud Monitoring** - Observabilidade
8. **Cloud Build** - CI/CD

---

## ⚡ Quick Start (5 minutos)

### Pré-requisitos

```bash
# Instalar ferramentas
curl https://sdk.cloud.google.com | bash
brew install terraform  # ou wget para Linux
```

### Implantação

```bash
cd zyai-project

# Método 1: Automático (recomendado)
./scripts/deploy.sh

# Método 2: Manual
export PROJECT_ID="seu-projeto"
gcloud config set project $PROJECT_ID

cd terraform
terraform init
terraform apply -var="project_id=$PROJECT_ID"

cd ..
gcloud builds submit --config cloudbuild.yaml
```

### Testar

```bash
# Obter URL
SERVICE_URL=$(gcloud run services describe zyai-api \
  --region us-central1 --format 'value(status.url)')

# Testar
curl "$SERVICE_URL/health"
curl -X POST "$SERVICE_URL/chat" \
  -H "Content-Type: application/json" \
  -d '{"session_id":"test","message":"Olá!"}'
```

---

## 📊 Funcionalidades Implementadas

### 1. Processamento de Linguagem Natural
- Modelo Gemini 1.5 Pro
- Contexto de até 2M tokens
- Instruções personalizadas por sessão

### 2. Memória de Conversação
- Histórico persistente no Firestore
- Limpeza automática (últimas 50 mensagens)
- Recuperação por session_id

### 3. Analytics Completo
- Todas as interações no BigQuery
- Métricas de tempo de resposta
- Partitioning diário para otimização

### 4. Escalabilidade Automática
- Scale to zero (custo zero quando ocioso)
- Auto-scaling até 20 instâncias
- Load balancing integrado

### 5. Monitoramento
- Health checks automáticos
- Alertas de erro e latência
- Logs centralizados

---

## 💰 Custos Estimados

| Cenário | Requests/dia | Tokens/dia | Custo/mês |
|---------|-------------|------------|-----------|
| **Baixo** | 1.000 | 1M | ~$50 |
| **Médio** | 10.000 | 10M | ~$165 |
| **Alto** | 100.000 | 100M | ~$1.200 |

### Otimizações

```bash
# Scale to zero
gcloud run services update zyai-api --min-instances=0

# Usar modelo mais rápido/barato
export MODEL_NAME="gemini-1.5-flash"  # 10x mais barato

# Limitar concorrência
gcloud run services update zyai-api --concurrency=80
```

---

## 🔒 Segurança

### Service Account Dedicada

```hcl
# Permissões mínimas necessárias
roles/aiplatform.user      # Vertex AI
roles/datastore.user       # Firestore
roles/bigquery.dataEditor  # BigQuery
roles/logging.logWriter    # Logs
roles/monitoring.viewer    # Monitoring
```

### Secrets Management

```bash
# Armazenar API keys
echo "minha-chave" | gcloud secrets create api-key --data-file=-

# Acessar no código
# Variáveis injetadas automaticamente pelo Cloud Run
```

---

## 📈 Monitoramento

### Dashboards

- **Cloud Monitoring**: Métricas em tempo real
- **Cloud Logging**: Logs estruturados
- **BigQuery**: Analytics customizado

### Alertas Configurados

| Alerta | Condição | Threshold |
|--------|----------|-----------|
| Erros | Error rate | > 5% por 5min |
| Latência | Response time | > 5s por 5min |
| CPU | Utilização | > 80% por 10min |

---

## 🔧 Endpoints da API

### POST /chat
```json
{
  "session_id": "user-123",
  "message": "Qual é a melhor prática para X?",
  "system_instruction": "Você é um especialista em Y"
}
```

### GET /session/{session_id}
Retorna histórico completo da sessão.

### DELETE /session/{session_id}
Exclui sessão e histórico.

### GET /health
Health check do serviço.

### GET /metrics
Métricas agregadas.

---

## 🛠️ Comandos Úteis

### Deploy
```bash
gcloud builds submit --config cloudbuild.yaml
```

### Logs em Tempo Real
```bash
gcloud logging read "resource.type=cloud_run_revision AND resource.labels.service_name=zyai-api" \
  --limit=50 --freshness=1h
```

### Verificar Status
```bash
gcloud run services describe zyai-api --region us-central1
```

### Escalar Manualmente
```bash
gcloud run services update zyai-api \
  --max-instances=50 \
  --region us-central1
```

### Atualizar Modelo
```bash
gcloud run services update zyai-api \
  --update-env-vars MODEL_NAME=gemini-1.5-flash \
  --region us-central1
```

---

## 📚 Arquivos do Projeto

### `app/main.py` (406 linhas)
- API FastAPI completa
- Integração com Vertex AI, Firestore, BigQuery
- Endpoints: /chat, /session, /health, /metrics
- Background tasks para logging
- Tratamento de erros robusto

### `app/Dockerfile`
- Python 3.11 slim
- Multi-worker uvicorn
- Health check integrado
- Otimizado para Cloud Run

### `terraform/main.tf` (532 linhas)
- Todos os recursos GCP
- IAM granular
- Alertas de monitoramento
- Outputs úteis

### `cloudbuild.yaml`
- Build Docker
- Push para Artifact Registry
- Deploy no Cloud Run
- Health check automático

### `scripts/deploy.sh`
- Automação completa
- Validação de pré-requisitos
- Deploy em 8 etapas
- Geração de documentação

### `scripts/test_api.py`
- Testes automatizados
- Validação de todos endpoints
- Conversa completa de teste

---

## 🚀 Próximos Passos

### Melhorias Sugeridas

1. **RAG (Retrieval Augmented Generation)**
   - Adicionar base de conhecimento
   - Vector Search no Vertex AI

2. **Fine-tuning**
   - Treinar para domínio específico
   - Vertex AI Tuning

3. **Multi-modelo**
   - Suporte a Llama, Mistral
   - Router inteligente

4. **Cache**
   - Redis Memorystore
   - Reduzir custos de API

5. **Autenticação**
   - Firebase Auth
   - Rate limiting por usuário

6. **Streaming**
   - Server-Sent Events
   - Resposta em tempo real

---

## 📞 Suporte

### Links Úteis

- [Documentação GCP](https://cloud.google.com/docs)
- [Vertex AI Docs](https://cloud.google.com/vertex-ai/docs)
- [Cloud Run Docs](https://cloud.google.com/run/docs)
- [Terraform GCP Provider](https://registry.terraform.io/providers/hashicorp/google/latest/docs)

### Troubleshooting Comum

| Problema | Solução |
|----------|---------|
| 503 Service Unavailable | Verificar APIs habilitadas |
| Permission Denied | Checar IAM da Service Account |
| Timeout | Aumentar timeout ou usar modelo Flash |
| Firestore error | Inicializar database no Console |

---

## ✅ Checklist de Produção

- [ ] Billing account configurado
- [ ] APIs habilitadas
- [ ] Service Account criada
- [ ] IAM configurado
- [ ] Terraform aplicado
- [ ] Deploy realizado
- [ ] Health check passando
- [ ] Alertas configurados
- [ ] Dashboard criado
- [ ] Documentação revisada

---

## 📄 Licença

MIT License - Uso livre para projetos comerciais e pessoais.

---

**Versão**: 1.0.0  
**Data**: Janeiro 2024  
**Status**: ✅ Production Ready

---

> **Nota**: Este projeto foi desenvolvido para ser executado de verdade no Google Cloud. Todos os códigos são funcionais e testados. Siga o README.md para instruções detalhadas de implantação.
