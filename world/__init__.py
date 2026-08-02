"""
Módulo World - Terreno, Gerador Procedural e Objetos do Mundo
"""

import numpy as np
import math
from pygame.math import Vector3

import config


class PerlinNoise:
    """Gerador de ruído Perlin para geração procedural de terreno"""
    
    def __init__(self, seed=None):
        self.seed = seed if seed is not None else np.random.randint(0, 10000)
        np.random.seed(self.seed)
        self.permutation = np.random.permutation(256)
        self.p = np.concatenate([self.permutation, self.permutation])
        
    def fade(self, t):
        """Função de suavização"""
        return t * t * t * (t * (t * 6 - 15) + 10)
    
    def lerp(self, a, b, t):
        """Interpolação linear"""
        return a + t * (b - a)
    
    def grad(self, hash_val, x, y):
        """Calcula o gradiente"""
        h = hash_val & 3
        if h == 0:
            return x + y
        elif h == 1:
            return -x + y
        elif h == 2:
            return x - y
        else:
            return -x - y
    
    def noise_2d(self, x, y):
        """Gera ruído 2D em uma posição"""
        # Coordenadas inteiras e fracionárias
        xi = int(math.floor(x)) & 255
        yi = int(math.floor(y)) & 255
        xf = x - math.floor(x)
        yf = y - math.floor(y)
        
        # Vetores de gradiente
        u = self.fade(xf)
        v = self.fade(yf)
        
        # Hash dos cantos
        aa = self.p[self.p[xi] + yi]
        ab = self.p[self.p[xi] + yi + 1]
        ba = self.p[self.p[xi + 1] + yi]
        bb = self.p[self.p[xi + 1] + yi + 1]
        
        # Interpolação
        x1 = self.lerp(self.grad(aa, xf, yf), self.grad(ba, xf - 1, yf), u)
        x2 = self.lerp(self.grad(ab, xf, yf - 1), self.grad(bb, xf - 1, yf - 1), u)
        
        return self.lerp(x1, x2, v)
    
    def octave_noise(self, x, y, octaves=4, persistence=0.5):
        """Ruído com múltiplas oitavas para mais detalhe"""
        total = 0
        frequency = 1
        amplitude = 1
        max_value = 0
        
        for _ in range(octaves):
            total += self.noise_2d(x * frequency, y * frequency) * amplitude
            max_value += amplitude
            amplitude *= persistence
            frequency *= 2
        
        return total / max_value


class Terrain:
    """Geração e gerenciamento do terreno"""
    
    def __init__(self, world_size=config.WORLD_SIZE, tile_size=config.TILE_SIZE):
        self.world_size = world_size
        self.tile_size = tile_size
        self.heights = np.zeros((world_size, world_size))
        self.biomes = np.zeros((world_size, world_size), dtype=int)
        self.noise_gen = PerlinNoise()
        
        self.generate()
        
    def generate(self):
        """Gera o terreno usando ruído Perlin"""
        scale = 0.1  # Escala do ruído
        
        for x in range(self.world_size):
            for z in range(self.world_size):
                # Ruído para altura
                height_noise = self.noise_gen.octave_noise(
                    x * scale, z * scale, octaves=4, persistence=0.5
                )
                
                # Mapear para altura do terreno (0 a 1)
                height = (height_noise + 1) / 2
                height = np.clip(height, 0, 1)
                
                # Criar variação mais interessante
                height = height ** 1.5  # Mais áreas baixas
                
                self.heights[x, z] = height
                
                # Determinar bioma baseado na altura e umidade
                moisture = self.noise_gen.octave_noise(
                    x * scale * 1.3, z * scale * 1.3, octaves=3, persistence=0.5
                )
                moisture = (moisture + 1) / 2
                
                if height < config.WATER_LEVEL:
                    self.biomes[x, z] = 0  # Água
                elif height < 0.35:
                    self.biomes[x, z] = 1  # Praia/areia
                elif moisture < 0.4:
                    self.biomes[x, z] = 2  # Deserto
                elif moisture < 0.6:
                    self.biomes[x, z] = 3  # Grama
                else:
                    self.biomes[x, z] = 4  # Floresta
                    
    def get_height(self, x, z):
        """Obtém a altura em uma posição específica"""
        # Converter para coordenadas do grid
        gx = int((x + self.world_size * self.tile_size / 2) / self.tile_size)
        gz = int((z + self.world_size * self.tile_size / 2) / self.tile_size)
        
        gx = max(0, min(self.world_size - 1, gx))
        gz = max(0, min(self.world_size - 1, gz))
        
        return self.heights[gx, gz] * 5  # Escalar altura
    
    def get_biome(self, x, z):
        """Obtém o bioma em uma posição"""
        gx = int((x + self.world_size * self.tile_size / 2) / self.tile_size)
        gz = int((z + self.world_size * self.tile_size / 2) / self.tile_size)
        
        gx = max(0, min(self.world_size - 1, gx))
        gz = max(0, min(self.world_size - 1, gz))
        
        return self.biomes[gx, gz]
    
    def is_water(self, x, z):
        """Verifica se uma posição é água"""
        return self.get_height(x, z) < config.WATER_LEVEL * 5


class WorldObject:
    """Classe base para objetos do mundo"""
    
    def __init__(self, position, object_type):
        self.position = Vector3(position)
        self.object_type = object_type
        self.active = True
        self.health = 100
        
    def update(self, delta_time):
        pass
        
    def render(self, renderer, camera):
        pass


class Tree(WorldObject):
    """Árvore com tronco cilíndrico e copa esférica"""
    
    def __init__(self, position, size_variation=1.0):
        super().__init__(position, "tree")
        self.height = 2.0 + np.random.uniform(-0.5, 0.5) * size_variation
        self.trunk_radius = 0.15 * size_variation
        self.crown_radius = 0.8 + np.random.uniform(-0.2, 0.3) * size_variation
        self.resource_type = "wood"
        self.resource_amount = np.random.randint(3, 8)
        
    def get_mesh_data(self, renderer):
        """Retorna os dados de malha para renderização"""
        settings = config.get_current_settings()
        detail = settings["tree_detail"]
        
        if detail == "low":
            segments = 8
        elif detail == "medium":
            segments = 12
        else:
            segments = 16
            
        from engine import generate_cylinder, generate_sphere
        
        trunk_verts, trunk_norms, trunk_tex = generate_cylinder(
            segments=segments, height=self.height
        )
        crown_verts, crown_norms, crown_tex = generate_sphere(segments=segments)
        
        return {
            "trunk": {"vertices": trunk_verts, "normals": trunk_norms, "tex_coords": trunk_tex},
            "crown": {"vertices": crown_verts, "normals": crown_norms, "tex_coords": crown_tex}
        }


class ResourceNode(WorldObject):
    """Nó de recurso coletável (pedra, comida, etc.)"""
    
    def __init__(self, position, resource_type):
        super().__init__(position, f"resource_{resource_type}")
        self.resource_type = resource_type
        self.resource_amount = np.random.randint(1, 5)
        self.scale = 0.3 + np.random.uniform(0, 0.3)
        
    def harvest(self):
        """Coleta o recurso"""
        if self.resource_amount > 0:
            amount = min(self.resource_amount, np.random.randint(1, 3))
            self.resource_amount -= amount
            if self.resource_amount <= 0:
                self.active = False
            return self.resource_type, amount
        return None, 0


class GrassPatch(WorldObject):
    """Patches de grama (billboard sprites)"""
    
    def __init__(self, position):
        super().__init__(position, "grass")
        self.height = 0.15 + np.random.uniform(-0.05, 0.1)
        self.rotation = np.random.uniform(0, 360)


class BuildingPart(WorldObject):
    """Parte de construção (parede, teto, chão)"""
    
    def __init__(self, position, part_type="wall"):
        super().__init__(position, f"building_{part_type}")
        self.part_type = part_type
        self.health = 50
        
        if part_type == "wall":
            self.dimensions = (0.2, 2.0, 2.0)
        elif part_type == "floor":
            self.dimensions = (2.0, 0.2, 2.0)
        elif part_type == "ceiling":
            self.dimensions = (2.0, 0.2, 2.0)
        elif part_type == "pillar":
            self.dimensions = (0.3, 3.0, 0.3)


class WorldManager:
    """Gerencia todos os objetos do mundo"""
    
    def __init__(self):
        self.terrain = Terrain()
        self.objects = []
        self.resources = []
        self.buildings = []
        self.enemies = []
        
        self.populate_world()
        
    def populate_world(self):
        """Popula o mundo com árvores, recursos e grama"""
        settings = config.get_current_settings()
        
        for x in range(self.terrain.world_size):
            for z in range(self.terrain.world_size):
                world_x = (x - self.terrain.world_size / 2) * self.terrain.tile_size
                world_z = (z - self.terrain.world_size / 2) * self.terrain.tile_size
                
                biome = self.terrain.biomes[x, z]
                height = self.terrain.heights[x, z]
                
                # Pular água
                if biome == 0:
                    continue
                
                # Chance de spawn baseada no bioma
                spawn_chance = np.random.uniform(0, 1)
                
                # Árvores em florestas e gramados
                if biome == 4 and spawn_chance < 0.3:
                    tree = Tree((world_x, height * 5, world_z))
                    self.objects.append(tree)
                elif biome == 3 and spawn_chance < 0.1:
                    tree = Tree((world_x, height * 5, world_z))
                    self.objects.append(tree)
                
                # Recursos
                if spawn_chance > 0.95 and biome != 0:
                    resource_type = np.random.choice(["stone", "food"])
                    resource = ResourceNode((world_x, height * 5, world_z), resource_type)
                    self.resources.append(resource)
                
                # Grama
                if settings["grass_enabled"] and biome == 3 and spawn_chance < 0.5:
                    grass = GrassPatch((world_x, height * 5, world_z))
                    # Adicionar à lista de objetos para renderização
                    # (implementação simplificada)
                    
    def get_all_renderable_objects(self):
        """Retorna todos os objetos renderizáveis"""
        return self.objects + self.resources + self.buildings
    
    def spawn_enemy(self, enemy_type, position):
        """Spawn de inimigo"""
        from entities import Enemy
        enemy = Enemy(position, enemy_type)
        self.enemies.append(enemy)
        
    def remove_enemy(self, enemy):
        """Remove inimigo da lista"""
        if enemy in self.enemies:
            self.enemies.remove(enemy)
            
    def update(self, delta_time, time_of_day):
        """Atualiza todos os objetos do mundo"""
        for obj in self.objects:
            obj.update(delta_time)
            
        for resource in self.resources:
            if not resource.active:
                self.resources.remove(resource)
                
        # Atualizar inimigos
        for enemy in self.enemies:
            enemy.update(delta_time, self)
            
        # Spawn de inimigos baseado na hora do dia
        self.manage_enemy_spawns(time_of_day)
        
    def manage_enemy_spawns(self, time_of_day):
        """Gerencia spawn de inimigos baseado no ciclo dia/noite"""
        is_night = time_of_day < 0.25 or time_of_day > 0.75
        
        max_enemies = config.MAX_ENEMIES
        current_enemies = len(self.enemies)
        
        if current_enemies >= max_enemies:
            return
            
        # Chance de spawn aumentada à noite
        spawn_chance = 0.01 if not is_night else 0.03
        
        if np.random.uniform(0, 1) < spawn_chance:
            # Escolher tipo de inimigo
            if is_night and np.random.uniform(0, 1) < 0.3:
                enemy_type = "night_creature"
            else:
                enemy_type = "zombie"
                
            # Posição aleatória longe do jogador
            angle = np.random.uniform(0, 2 * math.pi)
            distance = np.random.uniform(20, 40)
            spawn_x = distance * math.cos(angle)
            spawn_z = distance * math.sin(angle)
            spawn_y = self.terrain.get_height(spawn_x, spawn_z)
            
            self.spawn_enemy(enemy_type, (spawn_x, spawn_y, spawn_z))
            
    def check_collision(self, position, radius=0.5):
        """Verifica colisão com objetos do mundo"""
        # Verificar terreno
        terrain_height = self.terrain.get_height(position[0], position[2])
        
        # Verificar objetos
        for obj in self.objects + self.buildings:
            dist = np.linalg.norm(np.array(obj.position) - np.array(position))
            if dist < radius:
                return True
                
        return False
