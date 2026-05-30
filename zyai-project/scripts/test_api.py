"""
Script de teste local da API ZYAI
Execute após o deploy para validar a API
"""
import requests
import json
import time
from typing import Optional

# Configure com a URL do seu serviço Cloud Run
SERVICE_URL = "https://zyai-api-XXXXXXXX.us-central1.run.app"

def print_response(title: str, data: dict):
    """Formata e imprime resposta da API"""
    print(f"\n{'='*60}")
    print(f"{title}")
    print('='*60)
    print(json.dumps(data, indent=2, ensure_ascii=False))
    print('='*60)

def test_health():
    """Testa health check"""
    print("\n🔍 Testando Health Check...")
    try:
        response = requests.get(f"{SERVICE_URL}/health", timeout=10)
        response.raise_for_status()
        print_response("✅ Health Check", response.json())
        return True
    except Exception as e:
        print(f"❌ Erro no health check: {str(e)}")
        return False

def test_metrics():
    """Testa endpoint de métricas"""
    print("\n🔍 Testando Metrics...")
    try:
        response = requests.get(f"{SERVICE_URL}/metrics", timeout=10)
        response.raise_for_status()
        print_response("✅ Metrics", response.json())
        return True
    except Exception as e:
        print(f"❌ Erro no metrics: {str(e)}")
        return False

def test_chat(session_id: str, message: str, system_instruction: Optional[str] = None):
    """Testa endpoint de chat"""
    print(f"\n💬 Enviando mensagem para sessão {session_id}...")
    
    payload = {
        "session_id": session_id,
        "message": message
    }
    
    if system_instruction:
        payload["system_instruction"] = system_instruction
    
    try:
        start_time = time.time()
        response = requests.post(
            f"{SERVICE_URL}/chat",
            json=payload,
            timeout=60
        )
        elapsed = time.time() - start_time
        response.raise_for_status()
        
        data = response.json()
        data["elapsed_time_seconds"] = round(elapsed, 2)
        print_response(f"✅ Chat Response ({elapsed:.2f}s)", data)
        return data
    except Exception as e:
        print(f"❌ Erro no chat: {str(e)}")
        return None

def test_get_session(session_id: str):
    """Testa recuperação de histórico"""
    print(f"\n📜 Recuperando histórico da sessão {session_id}...")
    try:
        response = requests.get(
            f"{SERVICE_URL}/session/{session_id}",
            timeout=10
        )
        response.raise_for_status()
        print_response(f"✅ Session History", response.json())
        return True
    except requests.exceptions.HTTPError as e:
        if e.response.status_code == 404:
            print(f"⚠️ Sessão {session_id} não encontrada (pode ser a primeira mensagem)")
            return True
        print(f"❌ Erro ao recuperar sessão: {str(e)}")
        return False
    except Exception as e:
        print(f"❌ Erro: {str(e)}")
        return False

def test_delete_session(session_id: str):
    """Testa exclusão de sessão"""
    print(f"\n🗑️ Excluindo sessão {session_id}...")
    try:
        response = requests.delete(
            f"{SERVICE_URL}/session/{session_id}",
            timeout=10
        )
        response.raise_for_status()
        print_response(f"✅ Delete Session", response.json())
        return True
    except Exception as e:
        print(f"❌ Erro ao excluir sessão: {str(e)}")
        return False

def run_conversation_test(session_id: str):
    """Executa uma conversa completa de teste"""
    print(f"\n🚀 Iniciando teste de conversa completa (sessão: {session_id})")
    
    # Mensagem 1
    test_chat(
        session_id=session_id,
        message="Olá! Qual é a melhor prática para arquitetar aplicações escaláveis na nuvem?",
        system_instruction="Você é uma arquiteta de nuvem sênior especializada em Google Cloud Platform."
    )
    
    time.sleep(1)
    
    # Mensagem 2 (com contexto)
    test_chat(
        session_id=session_id,
        message="E como eu implementaria isso especificamente no Cloud Run?"
    )
    
    time.sleep(1)
    
    # Mensagem 3 (seguindo o contexto)
    test_chat(
        session_id=session_id,
        message="Quais são os custos estimados para essa arquitetura?"
    )
    
    time.sleep(1)
    
    # Recuperar histórico
    test_get_session(session_id)
    
    # Excluir sessão
    test_delete_session(session_id)

def main():
    """Executa todos os testes"""
    print("="*60)
    print("🤖 ZYAI - Script de Teste da API")
    print("="*60)
    print(f"URL do serviço: {SERVICE_URL}")
    print("="*60)
    
    # Verifica se URL foi atualizada
    if "XXXXXXXX" in SERVICE_URL:
        print("\n⚠️ ATENÇÃO: Você precisa configurar a SERVICE_URL no início deste script!")
        print("Substitua 'https://zyai-api-XXXXXXXX.us-central1.run.app' pela URL real do seu serviço.")
        print("\nPara obter a URL:")
        print("  gcloud run services describe zyai-api --region us-central1 --format 'value(status.url)'")
        return
    
    # Executa testes básicos
    if not test_health():
        print("\n❌ Health check falhou. Verifique se o serviço está rodando.")
        return
    
    test_metrics()
    
    # Executa teste de conversa
    session_id = f"teste-{int(time.time())}"
    run_conversation_test(session_id)
    
    print("\n" + "="*60)
    print("✅ Todos os testes concluídos!")
    print("="*60)

if __name__ == "__main__":
    main()
