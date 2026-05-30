"""
ZYAI - API Principal
Servidor FastAPI para processamento de linguagem natural com Gemini 1.5 Pro
"""
import os
import json
import logging
from datetime import datetime
from typing import List, Optional, Dict, Any
from fastapi import FastAPI, HTTPException, Header, Depends, BackgroundTasks
from pydantic import BaseModel, Field
from google.cloud import aiplatform, firestore
from google.cloud import bigquery
import vertexai
from vertexai.generative_models import GenerativeModel, ChatSession, Content, Part

# Configuração de logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

app = FastAPI(
    title="ZYAI API",
    description="API de IA conversacional com memória persistente e aprendizado contínuo",
    version="1.0.0",
    docs_url="/docs",
    redoc_url="/redoc"
)

# Configurações do ambiente
PROJECT_ID = os.getenv("GOOGLE_CLOUD_PROJECT", "zyai-production-001")
LOCATION = os.getenv("GOOGLE_CLOUD_REGION", "us-central1")
MODEL_NAME = os.getenv("MODEL_NAME", "gemini-1.5-pro")
FIRESTORE_COLLECTION = "chat_sessions"
BIGQUERY_DATASET = "zyai_analytics"
BIGQUERY_TABLE = "interactions"

# Inicialização dos clientes GCP
try:
    vertexai.init(project=PROJECT_ID, location=LOCATION)
    db = firestore.Client(project=PROJECT_ID)
    bq_client = bigquery.Client(project=PROJECT_ID)
    model = GenerativeModel(MODEL_NAME)
    logger.info(f"Clientes GCP inicializados com sucesso para o projeto {PROJECT_ID}")
except Exception as e:
    logger.warning(f"Erro na inicialização dos clientes GCP: {str(e)}")
    db = None
    bq_client = None
    model = None


# Modelos de dados
class Message(BaseModel):
    role: str = Field(..., description="Papel do interlocutor: 'user' ou 'model'")
    content: str = Field(..., description="Conteúdo da mensagem")
    timestamp: Optional[str] = None


class ChatRequest(BaseModel):
    session_id: str = Field(..., description="ID único da sessão de chat")
    message: str = Field(..., description="Mensagem do usuário")
    system_instruction: Optional[str] = Field(
        default="Você é a ZYAI, uma assistente inteligente, prestativa e técnica especializada em arquitetura de nuvem e desenvolvimento de software.",
        description="Instrução personalizada para o sistema"
    )
    metadata: Optional[Dict[str, Any]] = Field(
        default=None,
        description="Metadados adicionais da requisição"
    )


class ChatResponse(BaseModel):
    response: str = Field(..., description="Resposta gerada pela IA")
    session_id: str = Field(..., description="ID da sessão")
    tokens_used: Optional[int] = Field(default=None, description="Número aproximado de tokens utilizados")
    processing_time_ms: Optional[float] = Field(default=None, description="Tempo de processamento em ms")


class SessionHistory(BaseModel):
    session_id: str
    history: List[Message]
    created_at: str
    updated_at: str
    message_count: int


class HealthCheck(BaseModel):
    status: str
    project: str
    model: str
    timestamp: str


# Funções auxiliares
def get_history_from_firestore(session_id: str) -> List[Content]:
    """Recupera histórico de conversas do Firestore"""
    if db is None:
        return []
    
    try:
        doc_ref = db.collection(FIRESTORE_COLLECTION).document(session_id)
        doc = doc_ref.get()
        
        if not doc.exists:
            return []
        
        history_data = doc.to_dict().get("history", [])
        contents = []
        for msg in history_data:
            role = "user" if msg["role"] == "user" else "model"
            contents.append(Content(role=role, parts=[Part.from_text(msg["content"])]))
        
        return contents
    except Exception as e:
        logger.error(f"Erro ao recuperar histórico: {str(e)}")
        return []


def save_history_to_firestore(session_id: str, history: List[dict], metadata: Optional[Dict] = None):
    """Salva histórico de conversas no Firestore"""
    if db is None:
        return
    
    try:
        doc_ref = db.collection(FIRESTORE_COLLECTION).document(session_id)
        
        now = datetime.utcnow().isoformat()
        
        # Verifica se documento já existe para manter metadados
        existing_doc = doc_ref.get()
        if existing_doc.exists:
            existing_data = existing_doc.to_dict()
            created_at = existing_data.get("created_at", now)
            message_count = existing_data.get("message_count", 0) + len(history)
        else:
            created_at = now
            message_count = len(history)
        
        doc_data = {
            "history": history,
            "updated_at": now,
            "created_at": created_at,
            "message_count": message_count,
            "last_message": history[-1] if history else None,
            "metadata": metadata or {}
        }
        
        doc_ref.set(doc_data, merge=True)
        logger.info(f"Histórico salvo para sessão {session_id}")
    except Exception as e:
        logger.error(f"Erro ao salvar histórico: {str(e)}")


def log_interaction_to_bigquery(
    session_id: str,
    user_message: str,
    ai_response: str,
    processing_time_ms: float,
    metadata: Optional[Dict] = None
):
    """Registra interação no BigQuery para analytics"""
    if bq_client is None:
        return
    
    try:
        table_ref = f"{PROJECT_ID}.{BIGQUERY_DATASET}.{BIGQUERY_TABLE}"
        
        row_data = {
            "session_id": session_id,
            "user_message": user_message,
            "ai_response": ai_response,
            "processing_time_ms": processing_time_ms,
            "timestamp": datetime.utcnow().isoformat(),
            "model_name": MODEL_NAME,
            "metadata": json.dumps(metadata) if metadata else None
        }
        
        errors = bq_client.insert_rows_json(table_ref, [row_data])
        if errors:
            logger.error(f"Erro ao inserir no BigQuery: {errors}")
        else:
            logger.info(f"Interação registrada no BigQuery para sessão {session_id}")
    except Exception as e:
        logger.error(f"Erro ao registrar no BigQuery: {str(e)}")


def create_bigquery_table():
    """Cria tabela do BigQuery se não existir"""
    if bq_client is None:
        return
    
    try:
        dataset_ref = bq_client.dataset(BIGQUERY_DATASET)
        try:
            bq_client.get_dataset(dataset_ref)
        except Exception:
            dataset = bigquery.Dataset(dataset_ref)
            dataset.location = LOCATION
            bq_client.create_dataset(dataset)
            logger.info(f"Dataset {BIGQUERY_DATASET} criado")
        
        table_ref = dataset_ref.table(BIGQUERY_TABLE)
        schema = [
            bigquery.SchemaField("session_id", "STRING", mode="REQUIRED"),
            bigquery.SchemaField("user_message", "STRING", mode="REQUIRED"),
            bigquery.SchemaField("ai_response", "STRING", mode="REQUIRED"),
            bigquery.SchemaField("processing_time_ms", "FLOAT"),
            bigquery.SchemaField("timestamp", "TIMESTAMP", mode="REQUIRED"),
            bigquery.SchemaField("model_name", "STRING"),
            bigquery.SchemaField("metadata", "STRING"),
        ]
        
        try:
            bq_client.get_table(table_ref)
        except Exception:
            table = bigquery.Table(table_ref, schema=schema)
            table.time_partitioning = bigquery.TimePartitioning(
                type_=bigquery.TimePartitioningType.DAY,
                field="timestamp"
            )
            bq_client.create_table(table)
            logger.info(f"Tabela {BIGQUERY_TABLE} criada")
    except Exception as e:
        logger.error(f"Erro ao criar tabela BigQuery: {str(e)}")


# Endpoints da API
@app.post("/chat", response_model=ChatResponse, tags=["Conversação"])
async def chat_endpoint(
    request: ChatRequest,
    background_tasks: BackgroundTasks
):
    """
    Processa uma mensagem de chat e retorna resposta da IA.
    Mantém contexto da conversa através do session_id.
    """
    import time
    start_time = time.time()
    
    if model is None:
        raise HTTPException(status_code=503, detail="Serviço de IA indisponível")
    
    try:
        # Recupera histórico
        history = get_history_from_firestore(request.session_id)
        
        # Configura modelo com instrução do sistema se for primeira mensagem
        if not history and request.system_instruction:
            current_model = GenerativeModel(
                MODEL_NAME,
                system_instruction=request.system_instruction
            )
            chat_session = current_model.start_chat(history=history)
        else:
            chat_session = model.start_chat(history=history)
        
        # Envia mensagem e recebe resposta
        response_obj = chat_session.send_message(request.message)
        ai_response = response_obj.text
        
        # Calcula tempo de processamento
        processing_time_ms = (time.time() - start_time) * 1000
        
        # Atualiza histórico
        updated_history = history + [
            {"role": "user", "content": request.message, "timestamp": datetime.utcnow().isoformat()},
            {"role": "model", "content": ai_response, "timestamp": datetime.utcnow().isoformat()}
        ]
        
        # Limita histórico para evitar contexto muito longo
        max_history = 50
        if len(updated_history) > max_history:
            updated_history = updated_history[-max_history:]
        
        # Salva histórico
        save_history_to_firestore(
            request.session_id,
            updated_history,
            request.metadata
        )
        
        # Registra no BigQuery em background
        background_tasks.add_task(
            log_interaction_to_bigquery,
            request.session_id,
            request.message,
            ai_response,
            processing_time_ms,
            request.metadata
        )
        
        logger.info(f"Sessão {request.session_id}: Processado em {processing_time_ms:.2f}ms")
        
        return ChatResponse(
            response=ai_response,
            session_id=request.session_id,
            processing_time_ms=round(processing_time_ms, 2)
        )
        
    except Exception as e:
        logger.error(f"Erro no processamento: {str(e)}")
        raise HTTPException(status_code=500, detail=f"Erro interno: {str(e)}")


@app.get("/session/{session_id}", response_model=SessionHistory, tags=["Sessões"])
async def get_session_history(session_id: str):
    """Retorna histórico completo de uma sessão"""
    if db is None:
        raise HTTPException(status_code=503, detail="Banco de dados indisponível")
    
    try:
        doc_ref = db.collection(FIRESTORE_COLLECTION).document(session_id)
        doc = doc_ref.get()
        
        if not doc.exists:
            raise HTTPException(status_code=404, detail="Sessão não encontrada")
        
        data = doc.to_dict()
        history = [
            Message(
                role=msg["role"],
                content=msg["content"],
                timestamp=msg.get("timestamp")
            )
            for msg in data.get("history", [])
        ]
        
        return SessionHistory(
            session_id=session_id,
            history=history,
            created_at=data.get("created_at", ""),
            updated_at=data.get("updated_at", ""),
            message_count=data.get("message_count", 0)
        )
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Erro ao recuperar sessão: {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.delete("/session/{session_id}", tags=["Sessões"])
async def delete_session(session_id: str):
    """Exclui uma sessão e seu histórico"""
    if db is None:
        raise HTTPException(status_code=503, detail="Banco de dados indisponível")
    
    try:
        doc_ref = db.collection(FIRESTORE_COLLECTION).document(session_id)
        doc_ref.delete()
        logger.info(f"Sessão {session_id} excluída")
        return {"status": "success", "message": f"Sessão {session_id} excluída"}
    except Exception as e:
        logger.error(f"Erro ao excluir sessão: {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/health", response_model=HealthCheck, tags=["Monitoramento"])
async def health_check():
    """Verifica saúde do serviço"""
    return HealthCheck(
        status="healthy",
        project=PROJECT_ID,
        model=MODEL_NAME,
        timestamp=datetime.utcnow().isoformat()
    )


@app.get("/metrics", tags=["Monitoramento"])
async def get_metrics():
    """Retorna métricas básicas do serviço"""
    if db is None:
        return {"error": "Banco de dados indisponível"}
    
    try:
        collection_ref = db.collection(FIRESTORE_COLLECTION)
        snapshot = collection_ref.count().get()
        total_sessions = snapshot[0][0].value
        
        return {
            "total_sessions": total_sessions,
            "model": MODEL_NAME,
            "project": PROJECT_ID,
            "region": LOCATION
        }
    except Exception as e:
        logger.error(f"Erro ao obter métricas: {str(e)}")
        return {"error": str(e)}


# Inicialização ao iniciar a aplicação
@app.on_event("startup")
async def startup_event():
    """Inicializa recursos ao iniciar a aplicação"""
    logger.info(f"Iniciando ZYAI API - Projeto: {PROJECT_ID}, Modelo: {MODEL_NAME}")
    create_bigquery_table()
    logger.info("ZYAI API inicializada com sucesso")


@app.on_event("shutdown")
async def shutdown_event():
    """Limpa recursos ao encerrar a aplicação"""
    logger.info("Encerrando ZYAI API")
