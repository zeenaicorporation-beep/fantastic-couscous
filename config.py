"""
Configurações do Jogo - Ajuste fácil de qualidade gráfica e parâmetros
"""

# Configurações da Janela
WINDOW_WIDTH = 1280
WINDOW_HEIGHT = 720
WINDOW_TITLE = "Desert Island Survival"
FULLSCREEN = False
VSYNC = True
MSAA_SAMPLES = 2  # 0 para desativar, 2 ou 4 para ativar

# Níveis de Qualidade Gráfica
QUALITY_PRESETS = {
    "low": {
        "resolution_scale": 0.5,
        "shadow_enabled": False,
        "fog_enabled": True,
        "water_quality": "basic",
        "tree_detail": "low",
        "grass_enabled": False,
        "bloom_enabled": False,
        "max_draw_distance": 30.0,
        "lod_bias": 0.7,
    },
    "medium": {
        "resolution_scale": 0.75,
        "shadow_enabled": True,
        "fog_enabled": True,
        "water_quality": "normal",
        "tree_detail": "medium",
        "grass_enabled": True,
        "bloom_enabled": False,
        "max_draw_distance": 50.0,
        "lod_bias": 0.5,
    },
    "high": {
        "resolution_scale": 1.0,
        "shadow_enabled": True,
        "fog_enabled": True,
        "water_quality": "high",
        "tree_detail": "high",
        "grass_enabled": True,
        "bloom_enabled": True,
        "max_draw_distance": 80.0,
        "lod_bias": 0.3,
    }
}

# Qualidade atual (modificável pelo menu)
CURRENT_QUALITY = "medium"

# Configurações do Mundo
WORLD_SIZE = 50  # Grid 50x50
TILE_SIZE = 2.0
WATER_LEVEL = 0.5
CHUNK_SIZE = 16

# Configurações do Jogador
PLAYER_SPEED = 5.0
PLAYER_RUN_SPEED = 8.0
PLAYER_SENSITIVITY = 0.002
PLAYER_HEIGHT = 1.8
PLAYER_EYE_HEIGHT = 1.6
JUMP_FORCE = 5.0
GRAVITY = 15.0

# Configurações de Sobrevivência
MAX_HEALTH = 100.0
MAX_HUNGER = 100.0
MAX_THIRST = 100.0
HUNGER_DECAY = 0.5  # por minuto
THIRST_DECAY = 0.8  # por minuto
HEALTH_REGEN = 0.1  # por segundo quando fome/sede > 50

# Configurações de Recursos
RESOURCE_TYPES = {
    "wood": {"name": "Madeira", "color": (139, 90, 43)},
    "stone": {"name": "Pedra", "color": (128, 128, 128)},
    "food": {"name": "Comida", "color": (255, 100, 100)}
}
MAX_INVENTORY_SLOTS = 6
STACK_SIZE = 99

# Configurações de Inimigos
ENEMY_TYPES = {
    "zombie": {
        "name": "Zumbi",
        "speed": 1.5,
        "health": 50,
        "damage": 10,
        "spawn_chance": 0.7,
        "active_day": True,
        "active_night": True
    },
    "night_creature": {
        "name": "Criatura Noturna",
        "speed": 4.0,
        "health": 30,
        "damage": 15,
        "spawn_chance": 0.3,
        "active_day": False,
        "active_night": True
    }
}
MAX_ENEMIES = 10

# Configurações de Ciclo Dia/Noite
DAY_LENGTH_SECONDS = 120  # 2 minutos por dia completo
SUNRISE_HOUR = 6
SUNSET_HOUR = 18
NIGHT_START_HOUR = 20
NIGHT_END_HOUR = 5

# Configurações de Renderização
FOV = 75.0
NEAR_PLANE = 0.1
FAR_PLANE = 100.0
FOG_DENSITY = 0.02
FOG_COLOR_DAY = (0.5, 0.7, 1.0)
FOG_COLOR_NIGHT = (0.05, 0.05, 0.1)

# Configurações de Áudio
MASTER_VOLUME = 0.7
MUSIC_VOLUME = 0.5
SFX_VOLUME = 0.8

# Controles (teclas padrão)
CONTROLS = {
    "forward": "W",
    "backward": "S",
    "left": "A",
    "right": "D",
    "jump": "SPACE",
    "run": "LSHIFT",
    "interact": "E",
    "inventory": "I",
    "attack": "MOUSE1",
    "build": "MOUSE2",
    "pause": "ESCAPE"
}

def get_current_settings():
    """Retorna as configurações baseadas na qualidade atual"""
    return QUALITY_PRESETS.get(CURRENT_QUALITY, QUALITY_PRESETS["medium"])

def set_quality(quality: str):
    """Define o nível de qualidade"""
    global CURRENT_QUALITY
    if quality in QUALITY_PRESETS:
        CURRENT_QUALITY = quality
        return True
    return False
