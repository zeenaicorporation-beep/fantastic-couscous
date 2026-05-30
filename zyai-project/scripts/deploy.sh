#!/bin/bash
# =============================================================================
# SCRIPT DE IMPLANTAÇÃO - ZYAI
# Guia passo a passo do zero ao deploy final
# =============================================================================

set -e  # Sai imediatamente em caso de erro

# Cores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Funções utilitárias
print_header() {
    echo -e "\n${BLUE}============================================================${NC}"
    echo -e "${BLUE}$1${NC}"
    echo -e "${BLUE}============================================================${NC}\n"
}

print_success() {
    echo -e "${GREEN}✓ $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}⚠ $1${NC}"
}

print_error() {
    echo -e "${RED}✗ $1${NC}"
}

check_prerequisites() {
    print_header "VERIFICANDO PRÉ-REQUISITOS"
    
    local missing_deps=()
    
    # Verifica gcloud
    if ! command -v gcloud &> /dev/null; then
        missing_deps+=("gcloud")
    else
        print_success "gcloud CLI instalado: $(gcloud --version | head -n1)"
    fi
    
    # Verifica terraform
    if ! command -v terraform &> /dev/null; then
        missing_deps+=("terraform")
    else
        print_success "Terraform instalado: $(terraform --version | head -n1)"
    fi
    
    # Verifica docker (opcional para testes locais)
    if command -v docker &> /dev/null; then
        print_success "Docker instalado: $(docker --version)"
    else
        print_warning "Docker não encontrado (opcional para testes locais)"
    fi
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        print_error "Dependências faltando: ${missing_deps[*]}"
        echo ""
        echo "Instale as dependências:"
        echo "  - gcloud: https://cloud.google.com/sdk/docs/install"
        echo "  - terraform: https://developer.hashicorp.com/terraform/downloads"
        exit 1
    fi
    
    print_success "Todos os pré-requisitos verificados!"
}

authenticate_gcp() {
    print_header "AUTENTICANDO NO GOOGLE CLOUD"
    
    echo "Faça login na sua conta Google Cloud:"
    gcloud auth login --quiet
    
    echo ""
    echo "Configure o projeto padrão:"
    read -p "Digite o PROJECT_ID (ou pressione Enter para usar o atual): " project_input
    
    if [ -n "$project_input" ]; then
        gcloud config set project "$project_input"
    fi
    
    PROJECT_ID=$(gcloud config get-value project)
    
    if [ -z "$PROJECT_ID" ]; then
        print_error "Nenhum projeto configurado!"
        exit 1
    fi
    
    print_success "Projetos configurado: $PROJECT_ID"
    
    # Verifica permissões
    echo ""
    echo "Verificando permissões..."
    if ! gcloud projects describe "$PROJECT_ID" &> /dev/null; then
        print_error "Você não tem acesso ao projeto $PROJECT_ID"
        exit 1
    fi
    
    print_success "Permissões verificadas!"
}

enable_required_apis() {
    print_header "HABILITANDO APIS NECESSÁRIAS"
    
    local apis=(
        "run.googleapis.com"
        "aiplatform.googleapis.com"
        "firestore.googleapis.com"
        "secretmanager.googleapis.com"
        "cloudbuild.googleapis.com"
        "artifactregistry.googleapis.com"
        "logging.googleapis.com"
        "monitoring.googleapis.com"
        "bigquery.googleapis.com"
    )
    
    echo "Habilitando APIs..."
    for api in "${apis[@]}"; do
        echo -n "  - $api ... "
        if gcloud services enable "$api" --project="$PROJECT_ID" --quiet &> /dev/null; then
            echo -e "${GREEN}OK${NC}"
        else
            echo -e "${RED}FALHA${NC}"
        fi
    done
    
    print_success "APIs habilitadas! Aguardando propagação (30s)..."
    sleep 30
}

create_or_select_project() {
    print_header "CONFIGURANDO PROJETO GCP"
    
    echo "Opções:"
    echo "  1) Criar novo projeto"
    echo "  2) Usar projeto existente"
    read -p "Escolha uma opção [1-2]: " option
    
    case $option in
        1)
            read -p "Digite o nome do novo projeto: " project_name
            PROJECT_ID="zyai-$(date +%Y%m%d)-$(openssl rand -hex 3)"
            
            echo "Criando projeto: $PROJECT_ID..."
            gcloud projects create "$PROJECT_ID" --name="$project_name" --quiet
            
            if [ $? -eq 0 ]; then
                print_success "Projeto criado: $PROJECT_ID"
                gcloud config set project "$PROJECT_ID"
                
                # Linka conta de billing (necessário informar manualmente)
                print_warning "IMPORTANTE: Configure o billing account:"
                echo "  gcloud beta billing projects link $PROJECT_ID --billing-account=YOUR_BILLING_ACCOUNT_ID"
            else
                print_error "Falha ao criar projeto"
                exit 1
            fi
            ;;
        2)
            echo "Listando projetos acessíveis..."
            gcloud projects list --format="table(projectId,name)"
            
            read -p "Digite o PROJECT_ID: " PROJECT_ID
            gcloud config set project "$PROJECT_ID"
            print_success "Projeto selecionado: $PROJECT_ID"
            ;;
        *)
            print_error "Opção inválida"
            exit 1
            ;;
    esac
}

deploy_infrastructure() {
    print_header "IMPLANTANDO INFRAESTRUTURA COM TERRAFORM"
    
    cd terraform
    
    echo "Inicializando Terraform..."
    terraform init -backend=false
    
    echo ""
    echo "Planejando infraestrutura..."
    terraform plan -var="project_id=$PROJECT_ID" -out=tfplan
    
    echo ""
    read -p "Deseja aplicar as mudanças? [y/N]: " confirm
    if [[ ! $confirm =~ ^[Yy]$ ]]; then
        print_warning "Implantação cancelada"
        cd ..
        return
    fi
    
    echo "Aplicando infraestrutura..."
    terraform apply -auto-approve tfplan
    
    # Captura outputs
    SERVICE_URL=$(terraform output -raw service_url 2>/dev/null || echo "")
    
    if [ -n "$SERVICE_URL" ]; then
        print_success "Infraestrutura implantada!"
        echo "  URL do serviço: $SERVICE_URL"
    fi
    
    cd ..
}

build_and_deploy() {
    print_header "BUILD E DEPLOY DA APLICAÇÃO"
    
    echo "Enviando código para Cloud Build..."
    
    gcloud builds submit \
        --config cloudbuild.yaml \
        --project="$PROJECT_ID" \
        --substitutions=_REGION=us-central1,_REPO_ID=zyai-docker-repo \
        --timeout=20m \
        .
    
    if [ $? -eq 0 ]; then
        print_success "Build e deploy realizados com sucesso!"
    else
        print_error "Falha no build/deploy"
        exit 1
    fi
}

test_api() {
    print_header "TESTANDO A API"
    
    # Obtém URL do serviço
    SERVICE_URL=$(gcloud run services describe zyai-api \
        --region us-central1 \
        --format 'value(status.url)' 2>/dev/null)
    
    if [ -z "$SERVICE_URL" ]; then
        print_error "Não foi possível obter a URL do serviço"
        return
    fi
    
    print_success "URL do serviço: $SERVICE_URL"
    
    echo ""
    echo "Testando health check..."
    curl -s "$SERVICE_URL/health" | python3 -m json.tool
    
    echo ""
    echo "Enviando mensagem de teste..."
    curl -X POST "$SERVICE_URL/chat" \
        -H "Content-Type: application/json" \
        -d '{
            "session_id": "teste-deployment-001",
            "message": "Olá ZYAI! Explique brevemente o que é arquitetura serverless.",
            "system_instruction": "Você é a ZYAI, uma assistente técnica especializada em cloud computing."
        }' | python3 -m json.tool
    
    echo ""
    print_success "Testes concluídos!"
}

show_dashboard_info() {
    print_header "MONITORAMENTO E DASHBOARDS"
    
    echo "Acesse os dashboards no Google Cloud Console:"
    echo ""
    echo "  📊 Cloud Monitoring:"
    echo "     https://console.cloud.google.com/monitoring/dashboards?project=$PROJECT_ID"
    echo ""
    echo "  📝 Cloud Logging:"
    echo "     https://console.cloud.google.com/logs?project=$PROJECT_ID"
    echo ""
    echo "  🗄️ Firestore:"
    echo "     https://console.cloud.google.com/firestore?project=$PROJECT_ID"
    echo ""
    echo "  📈 BigQuery:"
    echo "     https://console.cloud.google.com/bigquery?project=$PROJECT_ID"
    echo ""
    echo "  ☁️ Cloud Run:"
    echo "     https://console.cloud.google.com/run?project=$PROJECT_ID"
}

generate_readme() {
    print_header "GERANDO DOCUMENTAÇÃO"
    
    cat > README.md << 'EOF'
# ZYAI - IA Conversacional no Google Cloud

## Visão Geral

ZYAI é uma plataforma de IA conversacional production-ready executada no Google Cloud Platform, utilizando Gemini 1.5 Pro via Vertex AI.

## Arquitetura

```
┌─────────────┐     ┌──────────────┐     ┌─────────────┐
│   Usuário   │────▶│  Cloud Run   │────▶│  Vertex AI  │
└─────────────┘     │   (FastAPI)  │     │ (Gemini)    │
                    └──────────────┘     └─────────────┘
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

## Serviços Utilizados

- **Vertex AI**: Modelo Gemini 1.5 Pro
- **Cloud Run**: Backend serverless
- **Firestore**: Armazenamento de sessões
- **BigQuery**: Analytics e logs
- **Artifact Registry**: Repositório Docker
- **Secret Manager**: Gestão de secrets
- **Cloud Monitoring**: Monitoramento e alertas

## Endpoints da API

### POST /chat
Envia uma mensagem e recebe resposta da IA.

```bash
curl -X POST "https://YOUR_SERVICE_URL/chat" \
  -H "Content-Type: application/json" \
  -d '{
    "session_id": "user-123",
    "message": "Olá!",
    "system_instruction": "Instrução personalizada"
  }'
```

### GET /session/{session_id}
Recupera histórico de uma sessão.

### DELETE /session/{session_id}
Exclui uma sessão.

### GET /health
Health check do serviço.

### GET /metrics
Métricas do serviço.

## Implantação

### Pré-requisitos

- Conta Google Cloud com billing habilitado
- gcloud CLI instalado
- Terraform instalado

### Passos

1. Clone o repositório
2. Execute `./scripts/deploy.sh`
3. Siga as instruções no terminal

## Monitoramento

- Dashboard: Cloud Monitoring
- Logs: Cloud Logging
- Alertas: Configurados para alta latência e erros

## Custos Estimados

- Cloud Run: ~$0.0000025/vCPU-segundo
- Vertex AI: ~$0.000125/1K tokens (entrada) + ~$0.0005/1K tokens (saída)
- Firestore: ~$0.036/GB-mês
- BigQuery: ~$5/TB consultado

## Segurança

- Service Account com princípio do menor privilégio
- Secrets gerenciados pelo Secret Manager
- IAM granular por recurso

## Contribuição

1. Crie branch feature
2. Commit changes
3. Push para origin
4. Abra Pull Request

## Licença

MIT
EOF

    print_success "README.md gerado!"
}

main() {
    print_header "🚀 IMPLANTAÇÃO DA ZYAI - GOOGLE CLOUD"
    
    echo "Este script irá guiá-lo através da implantação completa da ZYAI."
    echo ""
    echo "Etapas:"
    echo "  1. Verificar pré-requisitos"
    echo "  2. Configurar projeto GCP"
    echo "  3. Autenticar no GCP"
    echo "  4. Habilitar APIs"
    echo "  5. Implantar infraestrutura (Terraform)"
    echo "  6. Build e Deploy (Cloud Build)"
    echo "  7. Testar API"
    echo "  8. Mostrar informações de monitoramento"
    echo ""
    
    read -p "Deseja continuar? [y/N]: " confirm
    if [[ ! $confirm =~ ^[Yy]$ ]]; then
        echo "Implantação cancelada."
        exit 0
    fi
    
    # Executa etapas
    check_prerequisites
    create_or_select_project
    authenticate_gcp
    enable_required_apis
    deploy_infrastructure
    build_and_deploy
    test_api
    show_dashboard_info
    generate_readme
    
    print_header "✅ IMPLANTAÇÃO CONCLUÍDA!"
    
    echo "Sua ZYAI está agora rodando no Google Cloud!"
    echo ""
    echo "Próximos passos recomendados:"
    echo "  1. Configure um domínio personalizado (opcional)"
    echo "  2. Adicione canais de notificação aos alertas"
    echo "  3. Revise as políticas de IAM"
    echo "  4. Monitore os custos no Billing Console"
    echo ""
    echo "Documentação completa em: README.md"
}

# Executa função main
main "$@"
