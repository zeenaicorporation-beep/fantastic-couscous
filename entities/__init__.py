"""
Módulo Entities - Jogador, Inimigos e Itens
"""

import pygame
from pygame.math import Vector3
import numpy as np
import math

import config


class Player:
    """Classe do jogador com movimentação FPS e sistema de sobrevivência"""
    
    def __init__(self, position=(0.0, 5.0, 0.0)):
        self.position = Vector3(position)
        self.velocity = Vector3(0, 0, 0)
        self.on_ground = False
        
        # Status de sobrevivência
        self.health = config.MAX_HEALTH
        self.hunger = config.MAX_HUNGER
        self.thirst = config.MAX_THIRST
        
        # Inventário
        self.inventory = []  # Lista de slots
        for _ in range(config.MAX_INVENTORY_SLOTS):
            self.inventory.append({"item": None, "amount": 0})
            
        # Estado
        self.is_running = False
        self.selected_slot = 0
        self.current_tool = None
        
    def handle_input(self, keys, mouse_delta, delta_time):
        """Processa entrada do teclado e mouse"""
        from engine import Camera
        
        # Movimentação
        speed = config.PLAYER_RUN_SPEED if self.is_running else config.PLAYER_SPEED
        
        if keys[getattr(pygame, f"K_{config.CONTROLS['forward']}")]:
            self.move("forward", delta_time, speed)
        if keys[getattr(pygame, f"K_{config.CONTROLS['backward']}")]:
            self.move("backward", delta_time, speed)
        if keys[getattr(pygame, f"K_{config.CONTROLS['left']}")]:
            self.move("left", delta_time, speed)
        if keys[getattr(pygame, f"K_{config.CONTROLS['right']}")]:
            self.move("right", delta_time, speed)
            
        # Pulo
        if keys[getattr(pygame, f"K_{config.CONTROLS['jump']}")] and self.on_ground:
            self.jump()
            
        # Correr
        self.is_running = keys[getattr(pygame, f"K_{config.CONTROLS['run']}")]
        
        # Olhar com mouse
        camera = Camera.instance if hasattr(Camera, 'instance') else None
        if camera and (mouse_delta[0] != 0 or mouse_delta[1] != 0):
            camera.look(mouse_delta[0], mouse_delta[1])
            
    def move(self, direction, delta_time, speed):
        """Move o jogador na direção especificada"""
        from engine import Camera
        camera = Camera.instance if hasattr(Camera, 'instance') else None
        
        if camera:
            velocity = speed * delta_time
            
            if direction == "forward":
                new_pos = self.position + camera.front * velocity
            elif direction == "backward":
                new_pos = self.position - camera.front * velocity
            elif direction == "left":
                new_pos = self.position - camera.right * velocity
            elif direction == "right":
                new_pos = self.position + camera.right * velocity
            else:
                return
                
            # Verificar colisão simples
            if not self.check_collision(new_pos):
                self.position = new_pos
                
    def jump(self):
        """Aplica força de pulo"""
        self.velocity.y = config.JUMP_FORCE
        self.on_ground = False
        
    def update(self, delta_time, world):
        """Atualiza física e status do jogador"""
        # Aplicar gravidade
        self.velocity.y -= config.GRAVITY * delta_time
        
        # Atualizar posição
        new_y = self.position.y + self.velocity.y * delta_time
        
        # Colisão com terreno
        terrain_height = world.terrain.get_height(self.position.x, self.position.z)
        
        if new_y < terrain_height + config.PLAYER_HEIGHT:
            self.position.y = terrain_height + config.PLAYER_HEIGHT
            self.velocity.y = 0
            self.on_ground = True
        else:
            self.position.y = new_y
            self.on_ground = False
            
        # Decaimento de fome e sede
        self.hunger -= config.HUNGER_DECAY * delta_time / 60
        self.thirst -= config.THIRST_DECAY * delta_time / 60
        
        # Manter dentro dos limites
        self.hunger = max(0, min(config.MAX_HUNGER, self.hunger))
        self.thirst = max(0, min(config.MAX_THIRST, self.thirst))
        
        # Regeneração de vida se fome/sede altas
        if self.hunger > 50 and self.thirst > 50:
            self.health += config.HEALTH_REGEN * delta_time
            self.health = min(config.MAX_HEALTH, self.health)
            
        # Dano por fome/sede baixa
        if self.hunger <= 0 or self.thirst <= 0:
            self.health -= 0.5 * delta_time
            
        # Verificar morte
        if self.health <= 0:
            self.die()
            
    def check_collision(self, position):
        """Verifica colisão em uma posição"""
        # Implementação simplificada
        return False
        
    def add_item(self, item_type, amount=1):
        """Adiciona item ao inventário"""
        # Tentar empilhar primeiro
        for slot in self.inventory:
            if slot["item"] == item_type and slot["amount"] < config.STACK_SIZE:
                add_amount = min(amount, config.STACK_SIZE - slot["amount"])
                slot["amount"] += add_amount
                amount -= add_amount
                if amount <= 0:
                    return True
                    
        # Encontrar slot vazio
        for slot in self.inventory:
            if slot["item"] is None:
                slot["item"] = item_type
                slot["amount"] = min(amount, config.STACK_SIZE)
                return True
                
        return False  # Inventário cheio
        
    def remove_item(self, item_type, amount=1):
        """Remove item do inventário"""
        removed = 0
        for slot in self.inventory:
            if slot["item"] == item_type:
                remove_amount = min(amount - removed, slot["amount"])
                slot["amount"] -= remove_amount
                removed += remove_amount
                
                if slot["amount"] <= 0:
                    slot["item"] = None
                    slot["amount"] = 0
                    
                if removed >= amount:
                    return True
                    
        return False
        
    def get_item_count(self, item_type):
        """Conta quantidade de um item no inventário"""
        total = 0
        for slot in self.inventory:
            if slot["item"] == item_type:
                total += slot["amount"]
        return total
        
    def harvest_resource(self, resource):
        """Coleta recurso de um nó"""
        item, amount = resource.harvest()
        if item:
            if self.add_item(item, amount):
                return True
        return False
        
    def build_structure(self, part_type, position):
        """Constrói parte de estrutura"""
        # Verificar recursos necessários
        cost = {"wall": 5, "floor": 5, "ceiling": 5, "pillar": 3}
        required_wood = cost.get(part_type, 5)
        
        if self.get_item_count("wood") >= required_wood:
            self.remove_item("wood", required_wood)
            from world import BuildingPart
            building = BuildingPart(position, part_type)
            return building
        return None
        
    def die(self):
        """Lida com morte do jogador"""
        # Resetar stats
        self.health = config.MAX_HEALTH
        self.hunger = config.MAX_HUNGER
        self.thirst = config.MAX_THIRST
        # Teleportar para spawn (implementação futura)
        

class Enemy:
    """Classe base para inimigos"""
    
    def __init__(self, position, enemy_type="zombie"):
        self.position = Vector3(position)
        self.enemy_type = enemy_type
        
        # Obter stats do tipo
        type_config = config.ENEMY_TYPES.get(enemy_type, config.ENEMY_TYPES["zombie"])
        self.name = type_config["name"]
        self.speed = type_config["speed"]
        self.max_health = type_config["health"]
        self.health = self.max_health
        self.damage = type_config["damage"]
        self.active_day = type_config["active_day"]
        self.active_night = type_config["active_night"]
        
        # Estado
        self.state = "idle"  # idle, chasing, attacking
        self.target = None
        self.attack_cooldown = 0
        self.detection_range = 15.0
        self.attack_range = 2.0
        
    def update(self, delta_time, world_manager):
        """Atualiza comportamento do inimigo"""
        if self.attack_cooldown > 0:
            self.attack_cooldown -= delta_time
            
        # Verificar se deve estar ativo baseado na hora
        # (simplificado - sempre ativo por enquanto)
        
        # IA simples
        if self.target and self.target.health > 0:
            distance = self.position.distance_to(self.target.position)
            
            if distance <= self.attack_range:
                # Atacar
                if self.attack_cooldown <= 0:
                    self.attack(delta_time)
                    self.state = "attacking"
            elif distance <= self.detection_range:
                # Perseguir
                self.move_towards(self.target.position, delta_time)
                self.state = "chasing"
            else:
                self.state = "idle"
                self.target = None
        else:
            # Procurar alvo
            self.find_target(world_manager)
            self.state = "idle"
            
    def find_target(self, world_manager):
        """Procura alvo próximo"""
        # Simplificado: apenas verifica o jogador
        if world_manager and hasattr(world_manager, 'player'):
            player = world_manager.player
            distance = self.position.distance_to(player.position)
            if distance <= self.detection_range:
                self.target = player
                
    def move_towards(self, target_pos, delta_time):
        """Move em direção ao alvo"""
        direction = Vector3(target_pos) - self.position
        direction.y = 0  # Manter no mesmo nível
        if direction.length() > 0:
            direction.normalize_ip()
            self.position += direction * self.speed * delta_time
            
    def attack(self, delta_time):
        """Ataca o alvo"""
        if self.target:
            self.target.health -= self.damage
            self.attack_cooldown = 1.5  # 1.5 segundos entre ataques
            
    def take_damage(self, damage):
        """Recebe dano"""
        self.health -= damage
        if self.health <= 0:
            self.die()
            
    def die(self):
        """Lida com morte do inimigo"""
        self.active = False
        # Drop de itens poderia ser adicionado aqui


class Item:
    """Classe base para itens"""
    
    def __init__(self, item_type, amount=1):
        self.item_type = item_type
        self.amount = amount
        self.name = config.RESOURCE_TYPES.get(item_type, {}).get("name", item_type)
        self.color = config.RESOURCE_TYPES.get(item_type, {}).get("color", (255, 255, 255))
        
    def use(self, player):
        """Usa o item (implementado nas subclasses)"""
        if self.item_type == "food":
            player.hunger = min(config.MAX_HUNGER, player.hunger + 20)
            player.health = min(config.MAX_HEALTH, player.health + 5)
            return True
        elif self.item_type == "wood" or self.item_type == "stone":
            # Materiais de construção
            return False
        return False
