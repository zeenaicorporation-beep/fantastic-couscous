# Guia Definitivo de Implantação da ZYAI no Google Cloud

## 📋 Índice

1. [Visão Geral](#visão-geral)
2. [Arquitetura](#arquitetura)
3. [Pré-requisitos](#pré-requisitos)
4. [Implantação Rápida](#implantação-rápida)
5. [Implantação Manual Passo a Passo](#implantação-manual-passo-a-passo)
6. [API Reference](#api-reference)
7. [Monitoramento](#monitoramento)
8. [Custos](#custos)
9. [Segurança](#segurança)
10. [Troubleshooting](#troubleshooting)

---

## Visão Geral

A **ZYAI** é uma plataforma de IA conversacional production-ready executada no Google Cloud Platform, utilizando o modelo **Gemini 1.5 Pro** via Vertex AI.

### Características Principais

- ✅ **IA Real**: Utiliza Gemini 1.5 Pro com contexto de até 2M tokens
- ✅ **Memória Persistente**: Histórico de conversas armazenado no Firestore
- ✅ **Escalabilidade Automática**: Cloud Run escala de 0 a N instâncias
- ✅ **Analytics Completo**: Todas as interações registradas no BigQuery
- ✅ **IaC Reprodutível**: Infraestrutura gerenciada com Terraform
- ✅ **CI/CD Automatizado**: Deploy contínuo via Cloud Build
- ✅ **Monitoramento Integrado**: Alertas e dashboards no Cloud Monitoring

---

## Arquitetura

```
┌─────────────────┐
│     Usuário     │
└────────┬────────┘
         │ HTTPS
         ▼
┌─────────────────┐     ┌─────────────────┐
│   API Gateway   │────▶│    Cloud Run    │
│  (Cloud Load    │     │   (FastAPI)     │
│    Balancer)    │     │  4 workers      │
└─────────────────┘     └────────┬────────┘
                                 │
              ┌──────────────────┼──────────────────┐
              │                  │                  │
              ▼                  ▼                  ▼
     ┌────────────────┐ ┌────────────────┐ ┌────────────────┐
     │   Vertex AI    │ │   Firestore    │ │  Secret Manager│
     │  (Gemini 1.5)  │ │   (Histórico)  │ │   (API Keys)   │
     └────────────────┘ └────────────────┘ └────────────────┘
              │
              ▼
     ┌────────────────┐
     │    BigQuery    │
     │   (Analytics)  │
     └────────────────┘
```

### Serviços Utilizados

| Serviço | Finalidade | Custo Estimado |
|---------|-----------|----------------|
| Vertex AI | Modelo Gemini 1.5 Pro | ~$0.000125/1K tokens entrada |
| Cloud Run | Backend API REST | ~$0.0000025/vCPU-segundo |
| Firestore | Armazenamento sessões | ~$0.036/GB-mês |
| BigQuery | Analytics e logs | ~$5/TB consultado |
| Artifact Registry | Repositório Docker | ~$0.10/GB-mês |
| Secret Manager | Gestão de secrets | ~$0.06/secret/mês |
| Cloud Monitoring | Dashboards e alertas | Incluído (até limites) |

---

## Pré-requisitos

### Contas e Permissões

- [ ] Conta Google Cloud ativa
- [ ] Projeto GCP criado
- [ ] Billing account vinculado ao projeto
- [ ] Permissões: `Owner` ou `Editor` + `Service Account Admin`

### Ferramentas Locais

```bash
# Verificar instalações
gcloud --version
terraform --version
docker --version  # Opcional para testes locais
```

#### Instalação das Ferramentas

**gcloud CLI:**
```bash
# Linux
curl https://sdk.cloud.google.com | bash
exec -l $SHELL
gcloud init

# macOS
brew install --cask google-cloud-sdk
```

**Terraform:**
```bash
# Linux
wget https://releases.hashicorp.com/terraform/1.7.0/terraform_1.7.0_linux_amd64.zip
unzip terraform_1.7.0_linux_amd64.zip
sudo mv terraform /usr/local/bin/

# macOS
brew install terraform
```

---

## Implantação Rápida

### Método Automático (Recomendado)

```bash
# Clone o repositório
git clone <repo-url>
cd zyai-project

# Execute o script de implantação
chmod +x scripts/deploy.sh
./scripts/deploy.sh
```

O script irá:
1. Verificar pré-requisitos
2. Configurar projeto GCP
3. Habilitar APIs necessárias
4. Implantar infraestrutura com Terraform
5. Build e deploy da aplicação
6. Executar testes automáticos
7. Gerar documentação

---

## Implantação Manual Passo a Passo

### Passo 1: Criar Projeto GCP

```bash
# Criar novo projeto
PROJECT_ID="zyai-production-$(date +%Y%m%d)"
gcloud projects create "$PROJECT_ID" --name="ZYAI Production"

# Set como projeto ativo
gcloud config set project "$PROJECT_ID"

# Link billing account (substitua pelo seu ID)
BILLING_ACCOUNT_ID="XXXXXX-XXXXXX-XXXXXX"
gcloud beta billing projects link "$PROJECT_ID" \
  --billing-account="$BILLING_ACCOUNT_ID"
```

### Passo 2: Habilitar APIs

```bash
gcloud services enable \
  run.googleapis.com \
  aiplatform.googleapis.com \
  firestore.googleapis.com \
  secretmanager.googleapis.com \
  cloudbuild.googleapis.com \
  artifactregistry.googleapis.com \
  logging.googleapis.com \
  monitoring.googleapis.com \
  bigquery.googleapis.com \
  --project="$PROJECT_ID"

# Aguardar propagação
echo "Aguardando 30 segundos para propagação das APIs..."
sleep 30
```

### Passo 3: Configurar Terraform

```bash
cd terraform

# Inicializar Terraform
terraform init -backend=false

# Planejar infraestrutura
terraform plan \
  -var="project_id=$PROJECT_ID" \
  -var="region=us-central1" \
  -out=tfplan

# Aplicar infraestrutura
terraform apply -auto-approve tfplan

# Capturar outputs
export SERVICE_URL=$(terraform output -raw service_url)
export ARTIFACT_REGISTRY=$(terraform output -raw artifact_registry_url)

cd ..
```

### Passo 4: Build e Deploy

```bash
# Submeter build para Cloud Build
gcloud builds submit \
  --config cloudbuild.yaml \
  --project="$PROJECT_ID" \
  --substitutions=_REGION=us-central1,_REPO_ID=zyai-docker-repo \
  --timeout=20m \
  .

# Aguardar deploy concluir
echo "Aguardando deploy..."
sleep 30
```

### Passo 5: Testar API

```bash
# Obter URL do serviço
SERVICE_URL=$(gcloud run services describe zyai-api \
  --region us-central1 \
  --format 'value(status.url)')

# Health check
curl "$SERVICE_URL/health"

# Testar chat
curl -X POST "$SERVICE_URL/chat" \
  -H "Content-Type: application/json" \
  -d '{
    "session_id": "teste-001",
    "message": "Olá ZYAI! Como você funciona?",
    "system_instruction": "Você é uma assistente técnica especializada em cloud computing."
  }' | python3 -m json.tool
```

---

## API Reference

### Base URL
```
https://zyai-api-XXXXXXXX.us-central1.run.app
```

### Endpoints

#### POST /chat
Envia mensagem e recebe resposta da IA.

**Request:**
```json
{
  "session_id": "user-123",
  "message": "Qual é a melhor prática para escalar aplicações?",
  "system_instruction": "Você é um arquiteto de nuvem sênior.",
  "metadata": {
    "user_agent": "Mozilla/5.0...",
    "ip_address": "192.168.1.1"
  }
}
```

**Response:**
```json
{
  "response": "As melhores práticas incluem...",
  "session_id": "user-123",
  "processing_time_ms": 1234.56
}
```

#### GET /session/{session_id}
Recupera histórico completo de uma sessão.

**Response:**
```json
{
  "session_id": "user-123",
  "history": [
    {
      "role": "user",
      "content": "Olá!",
      "timestamp": "2024-01-15T10:30:00Z"
    },
    {
      "role": "model",
      "content": "Olá! Como posso ajudar?",
      "timestamp": "2024-01-15T10:30:05Z"
    }
  ],
  "created_at": "2024-01-15T10:30:00Z",
  "updated_at": "2024-01-15T10:35:00Z",
  "message_count": 10
}
```

#### DELETE /session/{session_id}
Exclui sessão e histórico.

**Response:**
```json
{
  "status": "success",
  "message": "Sessão user-123 excluída"
}
```

#### GET /health
Health check do serviço.

**Response:**
```json
{
  "status": "healthy",
  "project": "zyai-production-20240115",
  "model": "gemini-1.5-pro",
  "timestamp": "2024-01-15T10:30:00Z"
}
```

#### GET /metrics
Métricas do serviço.

**Response:**
```json
{
  "total_sessions": 150,
  "model": "gemini-1.5-pro",
  "project": "zyai-production-20240115",
  "region": "us-central1"
}
```

---

## Monitoramento

### Dashboards

Acesse no Console:
- **Cloud Monitoring**: https://console.cloud.google.com/monitoring
- **Cloud Logging**: https://console.cloud.google.com/logs
- **Cloud Trace**: https://console.cloud.google.com/traces

### Alertas Configurados

| Alerta | Condição | Ação |
|--------|----------|------|
| Alta taxa de erros | Error rate > 5% por 5min | Email/PubSub |
| Alta latência | Latência média > 5s por 5min | Email/PubSub |
| Uso de CPU alto | CPU > 80% por 10min | Email/PubSub |
| Memória insuficiente | Memória > 90% por 5min | Email/PubSub |

### Configurar Notificações

```bash
# Criar canal de notificação (ex: Slack via webhook)
gcloud alpha monitoring channels create \
  --display-name="ZYAI Alerts" \
  --type=slack \
  --channel-labels=webhook_url=https://hooks.slack.com/...
```

---

## Custos

### Estimativa Mensal (Cenário Médio)

| Recurso | Uso Estimado | Custo/Mês |
|---------|-------------|-----------|
| Cloud Run | 1M requests, 500 horas | ~$50 |
| Vertex AI | 10M tokens entrada/saída | ~$100 |
| Firestore | 1GB armazenamento, 100K reads | ~$5 |
| BigQuery | 10GB armazenamento, 1TB queries | ~$10 |
| Artifact Registry | 1GB | ~$0.10 |
| **Total** | | **~$165/mês** |

### Otimização de Custos

```bash
# Reduzir instâncias mínimas para 0 (scale to zero)
gcloud run services update zyai-api \
  --min-instances=0 \
  --region=us-central1

# Configurar timeout máximo
gcloud run services update zyai-api \
  --timeout=60s \
  --region=us-central1

# Limitar concorrência por instância
gcloud run services update zyai-api \
  --concurrency=80 \
  --region=us-central1
```

---

## Segurança

### Service Account

A ZYAI utiliza uma Service Account dedicada com princípio do menor privilégio:

```bash
# Verificar permissões
gcloud projects get-iam-policy $PROJECT_ID \
  --filter="bindings.members:zyai-runtime-sa"
```

### Secrets

```bash
# Adicionar API key externa
echo "minha-api-key-secreta" | gcloud secrets create my-api-key \
  --replication-policy="automatic" \
  --data-file=-

# Acessar secret no código
# A variável de ambiente é injetada automaticamente
```

### IAM Recomendado

```bash
# Desenvolvedores
gcloud projects add-iam-policy-binding $PROJECT_ID \
  --member="user:dev@empresa.com" \
  --role="roles/run.developer"

# Visualizadores
gcloud projects add-iam-policy-binding $PROJECT_ID \
  --member="user:viewer@empresa.com" \
  --role="roles/viewer"
```

---

## Troubleshooting

### Problema: API retorna 503

**Causa:** Serviço indisponível ou APIs não habilitadas.

**Solução:**
```bash
# Verificar status do serviço
gcloud run services describe zyai-api --region us-central1

# Verificar logs
gcloud logging read "resource.type=cloud_run_revision AND resource.labels.service_name=zyai-api" \
  --limit=50
```

### Problema: Erro de autenticação no Vertex AI

**Causa:** Service Account sem permissão.

**Solução:**
```bash
gcloud projects add-iam-policy-binding $PROJECT_ID \
  --member="serviceAccount:zyai-runtime-sa@$PROJECT_ID.iam.gserviceaccount.com" \
  --role="roles/aiplatform.user"
```

### Problema: Timeout nas requisições

**Causa:** Modelo demorando para responder.

**Solução:**
```bash
# Aumentar timeout
gcloud run services update zyai-api \
  --timeout=120s \
  --region=us-central1

# Ou usar modelo mais rápido (Gemini Flash)
export MODEL_NAME="gemini-1.5-flash"
```

### Problema: Firestore não grava

**Causa:** Database não inicializada ou permissões.

**Solução:**
```bash
# Verificar database
gcloud firestore databases describe --database='(default)'

# Conceder permissão
gcloud projects add-iam-policy-binding $PROJECT_ID \
  --member="serviceAccount:zyai-runtime-sa@$PROJECT_ID.iam.gserviceaccount.com" \
  --role="roles/datastore.user"
```

---

## Próximos Passos

### Melhorias Sugeridas

1. **RAG (Retrieval Augmented Generation)**: Adicionar base de conhecimento personalizada
2. **Fine-tuning**: Treinar modelo específico para seu domínio
3. **Multi-modelo**: Suporte a diferentes modelos (Gemini, Llama, Mistral)
4. **Cache de respostas**: Redis Memorystore para reduzir custos
5. **Rate limiting**: Controlar requisições por usuário
6. **Autenticação**: Firebase Auth ou Auth0

### Exemplo: Adicionar RAG

```python
# Adicionar ao main.py
from google.cloud import storage

def retrieve_context(query: str, top_k: int = 3) -> List[str]:
    """Busca documentos relevantes no Cloud Storage"""
    # Implementar busca vetorial ou keyword-based
    pass

# Modificar endpoint /chat para incluir contexto
context = retrieve_context(request.message)
augmented_message = f"Contexto: {context}\n\nPergunta: {request.message}"
```

---

## Suporte

- **Documentação Oficial GCP**: https://cloud.google.com/docs
- **Vertex AI Docs**: https://cloud.google.com/vertex-ai/docs
- **Cloud Run Docs**: https://cloud.google.com/run/docs
- **Issue Tracker**: https://github.com/seu-repo/zyai/issues

---

**Versão**: 1.0.0  
**Última atualização**: Janeiro 2024  
**Licença**: MIT
