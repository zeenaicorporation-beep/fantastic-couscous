terraform {
  required_version = ">= 1.5"
  required_providers {
    google = {
      source  = "hashicorp/google"
      version = "~> 5.0"
    }
    google-beta = {
      source  = "hashicorp/google-beta"
      version = "~> 5.0"
    }
  }

  backend "gcs" {
    # Bucket para armazenar estado do Terraform
    # Será criado manualmente ou via script inicial
    # bucket = "zyai-terraform-state"
    prefix = "zyai/state"
  }
}

# =============================================================================
# VARIÁVEIS
# =============================================================================

variable "project_id" {
  description = "ID do Projeto GCP"
  type        = string
  validation {
    condition     = can(regex("^[a-z][a-z0-9-]{4,28}[a-z0-9]$", var.project_id))
    error_message = "Project ID deve começar com letra, conter apenas letras minúsculas, números e hífens, e ter 6-30 caracteres."
  }
}

variable "region" {
  description = "Região principal do GCP"
  type        = string
  default     = "us-central1"
}

variable "environment" {
  description = "Ambiente (dev, staging, production)"
  type        = string
  default     = "production"
}

variable "service_name" {
  description = "Nome do serviço Cloud Run"
  type        = string
  default     = "zyai-api"
}

variable "model_name" {
  description = "Modelo do Vertex AI a ser utilizado"
  type        = string
  default     = "gemini-1.5-pro"
}

variable "min_instances" {
  description = "Número mínimo de instâncias Cloud Run"
  type        = number
  default     = 0
}

variable "max_instances" {
  description = "Número máximo de instâncias Cloud Run"
  type        = number
  default     = 20
}

variable "memory_limit" {
  description = "Limite de memória por instância (ex: 1Gi, 2Gi)"
  type        = string
  default     = "1Gi"
}

variable "cpu_limit" {
  description = "Limite de CPU por instância (ex: 1000m, 2000m)"
  type        = string
  default     = "1000m"
}

variable "enable_bigquery" {
  description = "Habilitar BigQuery para analytics"
  type        = bool
  default     = true
}

variable "allowed_regions" {
  description = "Lista de regiões permitidas para recursos"
  type        = list(string)
  default     = ["us-central1", "us-east1", "europe-west1"]
}

# =============================================================================
# PROVIDERS
# =============================================================================

provider "google" {
  project = var.project_id
  region  = var.region
}

provider "google-beta" {
  project = var.project_id
  region  = var.region
}

# =============================================================================
# APIS NECESSÁRIAS
# =============================================================================

locals {
  required_apis = [
    "run.googleapis.com",
    "aiplatform.googleapis.com",
    "firestore.googleapis.com",
    "secretmanager.googleapis.com",
    "cloudbuild.googleapis.com",
    "artifactregistry.googleapis.com",
    "logging.googleapis.com",
    "monitoring.googleapis.com",
    "bigquery.googleapis.com",
    "cloudresourcemanager.googleapis.com"
  ]
}

resource "google_project_service" "apis" {
  for_each = toset(local.required_apis)
  
  service            = each.key
  disable_on_destroy = false
  
  timeouts {
    create = "30m"
    update = "40m"
  }
}

# Aguarda todas as APIs estarem habilitadas
resource "time_sleep" "wait_for_apis" {
  depends_on = [google_project_service.apis]
  
  create_duration = "30s"
}

# =============================================================================
# SERVICE ACCOUNT
# =============================================================================

resource "google_service_account" "zyai_sa" {
  account_id   = "zyai-runtime-sa"
  display_name = "ZYAI Runtime Service Account"
  description  = "Service Account para execução da API ZYAI no Cloud Run"
  
  depends_on = [time_sleep.wait_for_apis]
}

# Permissões IAM para o Service Account
resource "google_project_iam_member" "vertex_ai_user" {
  project = var.project_id
  role    = "roles/aiplatform.user"
  member  = "serviceAccount:${google_service_account.zyai_sa.email}"
}

resource "google_project_iam_member" "firestore_user" {
  project = var.project_id
  role    = "roles/datastore.user"
  member  = "serviceAccount:${google_service_account.zyai_sa.email}"
}

resource "google_project_iam_member" "bigquery_user" {
  count   = var.enable_bigquery ? 1 : 0
  project = var.project_id
  role    = "roles/bigquery.dataEditor"
  member  = "serviceAccount:${google_service_account.zyai_sa.email}"
}

resource "google_project_iam_member" "logging_writer" {
  project = var.project_id
  role    = "roles/logging.logWriter"
  member  = "serviceAccount:${google_service_account.zyai_sa.email}"
}

resource "google_project_iam_member" "monitoring_viewer" {
  project = var.project_id
  role    = "roles/monitoring.viewer"
  member  = "serviceAccount:${google_service_account.zyai_sa.email}"
}

resource "google_project_iam_member" "artifactregistry_reader" {
  project = var.project_id
  role    = "roles/artifactregistry.reader"
  member  = "serviceAccount:${google_service_account.zyai_sa.email}"
}

# =============================================================================
# FIRESTORE
# =============================================================================

resource "google_firestore_database" "database" {
  name     = "(default)"
  location = var.region
  type     = "FIRESTORE_NATIVE"
  
  depends_on = [time_sleep.wait_for_apis]
  
  lifecycle {
    prevent_destroy = true
  }
}

# =============================================================================
# BIGQUERY
# =============================================================================

resource "google_bigquery_dataset" "analytics" {
  count       = var.enable_bigquery ? 1 : 0
  dataset_id  = "zyai_analytics"
  friendly_name = "ZYAI Analytics Dataset"
  description = "Dataset para armazenar métricas e logs de interações da ZYAI"
  location    = var.region
  
  default_table_expiration_ms = 7776000000 # 90 dias
  
  labels = {
    environment = var.environment
    application = "zyai"
  }
  
  depends_on = [time_sleep.wait_for_apis]
}

resource "google_bigquery_table" "interactions" {
  count       = var.enable_bigquery ? 1 : 0
  dataset_id  = google_bigquery_dataset.analytics[0].dataset_id
  table_id    = "interactions"
  deletion_protection = false
  
  time_partitioning {
    type  = "DAY"
    field = "timestamp"
  }
  
  schema = <<EOF
[
  {
    "name": "session_id",
    "type": "STRING",
    "mode": "REQUIRED"
  },
  {
    "name": "user_message",
    "type": "STRING",
    "mode": "REQUIRED"
  },
  {
    "name": "ai_response",
    "type": "STRING",
    "mode": "REQUIRED"
  },
  {
    "name": "processing_time_ms",
    "type": "FLOAT"
  },
  {
    "name": "timestamp",
    "type": "TIMESTAMP",
    "mode": "REQUIRED"
  },
  {
    "name": "model_name",
    "type": "STRING"
  },
  {
    "name": "metadata",
    "type": "STRING"
  }
]
EOF
  
  labels = {
    environment = var.environment
    application = "zyai"
  }
  
  depends_on = [google_bigquery_dataset.analytics]
}

# =============================================================================
# ARTIFACT REGISTRY
# =============================================================================

resource "google_artifact_registry_repository" "docker_repo" {
  repository_id = "zyai-docker-repo"
  format        = "DOCKER"
  location      = var.region
  description   = "Repositório Docker para imagens da ZYAI"
  
  labels = {
    environment = var.environment
    application = "zyai"
  }
  
  depends_on = [time_sleep.wait_for_apis]
}

# =============================================================================
# CLOUD RUN
# =============================================================================

resource "google_cloud_run_v2_service" "zyai_service" {
  name     = var.service_name
  location = var.region
  ingress  = "INGRESS_TRAFFIC_ALL"
  
  template {
    max_instance_request_concurrency = 80
    scaling {
      min_instance_count = var.min_instances
      max_instance_count = var.max_instances
    }
    
    volumes {
      name = "cloudsql"
      cloud_sql_instance {
        instances = []
      }
    }
    
    containers {
      image = "${var.region}-docker.pkg.dev/${var.project_id}/${google_artifact_registry_repository.docker_repo.repository_id}/zyai-api:latest"
      
      env {
        name  = "GOOGLE_CLOUD_PROJECT"
        value = var.project_id
      }
      env {
        name  = "GOOGLE_CLOUD_REGION"
        value = var.region
      }
      env {
        name  = "MODEL_NAME"
        value = var.model_name
      }
      env {
        name  = "LOG_LEVEL"
        value = "info"
      }
      
      resources {
        limits = {
          cpu    = var.cpu_limit
          memory = var.memory_limit
        }
      }
      
      startup_probe {
        timeout_seconds   = 240
        period_seconds    = 10
        failure_threshold = 3
        http_get {
          path = "/health"
        }
      }
      
      liveness_probe {
        timeout_seconds   = 10
        period_seconds    = 10
        failure_threshold = 3
        http_get {
          path = "/health"
        }
      }
    }
    
    service_account = google_service_account.zyai_sa.email
    
    vpc_access {
      connector = ""
      egress    = ""
    }
  }
  
  traffic {
    type    = "TRAFFIC_TARGET_ALLOCATION_TYPE_LATEST"
    percent = 100
  }
  
  binary_authorization {
    use_default = true
  }
  
  depends_on = [
    time_sleep.wait_for_apis,
    google_service_account.zyai_sa,
    google_artifact_registry_repository.docker_repo
  ]
  
  lifecycle {
    ignore_changes = [
      template[0].containers[0].image
    ]
  }
}

# Permite acesso público ao serviço
resource "google_cloud_run_v2_service_iam_member" "public_access" {
  name     = google_cloud_run_v2_service.zyai_service.name
  location = google_cloud_run_v2_service.zyai_service.location
  role     = "roles/run.invoker"
  member   = "allUsers"
}

# =============================================================================
# MONITORAMENTO E ALERTAS
# =============================================================================

resource "google_monitoring_alert_policy" "high_error_rate" {
  display_name = "ZYAI - Alta taxa de erros"
  combiner     = "OR"
  
  conditions {
    display_name = "Taxa de erro > 5%"
    
    condition_threshold {
      filter          = "resource.type=\"cloud_run_revision\" AND resource.labels.service_name=\"${var.service_name}\" AND metric.type=\"run.googleapis.com/request_count\" AND metric.label.response_code!=\"200\""
      duration        = "300s"
      comparison      = "COMPARISON_GT"
      threshold_value = 5
      
      aggregations {
        alignment_period   = "60s"
        per_series_aligner = "ALIGN_RATE"
      }
    }
  }
  
  notification_channels = []
  
  enabled = true
  
  depends_on = [google_cloud_run_v2_service.zyai_service]
}

resource "google_monitoring_alert_policy" "high_latency" {
  display_name = "ZYAI - Alta latência"
  combiner     = "OR"
  
  conditions {
    display_name = "Latência média > 5s"
    
    condition_threshold {
      filter          = "resource.type=\"cloud_run_revision\" AND resource.labels.service_name=\"${var.service_name}\" AND metric.type=\"run.googleapis.com/request_latencies\""
      duration        = "300s"
      comparison      = "COMPARISON_GT"
      threshold_value = 5000
      
      aggregations {
        alignment_period   = "60s"
        per_series_aligner = "ALIGN_MEAN"
      }
    }
  }
  
  notification_channels = []
  
  enabled = true
  
  depends_on = [google_cloud_run_v2_service.zyai_service]
}

# =============================================================================
# SECRET MANAGER (Exemplo para API Keys externas)
# =============================================================================

resource "google_secret_manager_secret" "api_keys" {
  secret_id = "zyai-api-keys"
  
  replication {
    auto {}
  }
  
  labels = {
    environment = var.environment
    application = "zyai"
  }
  
  depends_on = [time_sleep.wait_for_apis]
}

resource "google_secret_manager_secret_version" "api_keys_version" {
  secret      = google_secret_manager_secret.api_keys.id
  secret_data = "{}" # Substituir por chaves reais
  
  enabled = false # Desativado até inserir dados reais
}

# =============================================================================
# OUTPUTS
# =============================================================================

output "service_url" {
  description = "URL do serviço Cloud Run"
  value       = google_cloud_run_v2_service.zyai_service.uri
}

output "service_name" {
  description = "Nome do serviço Cloud Run"
  value       = google_cloud_run_v2_service.zyai_service.name
}

output "service_account_email" {
  description = "Email do Service Account"
  value       = google_service_account.zyai_sa.email
}

output "artifact_registry_url" {
  description = "URL do repositório Artifact Registry"
  value       = "${var.region}-docker.pkg.dev/${var.project_id}/${google_artifact_registry_repository.docker_repo.repository_id}"
}

output "bigquery_dataset" {
  description = "Nome do dataset BigQuery"
  value       = var.enable_bigquery ? google_bigquery_dataset.analytics[0].dataset_id : null
}

output "firestore_location" {
  description = "Localização do Firestore"
  value       = google_firestore_database.database.location
}
