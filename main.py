#!/usr/bin/env python3
"""
Desert Island Survival - Jogo de Sobrevivência 3D
Main Game Loop

Um jogo de sobrevivência em ilha deserta pós-apocalíptica
com gráficos 3D otimizados para hardware básico.

Controles:
- WASD: Mover
- Mouse: Olhar
- SHIFT: Correr
- E: Interagir/Coletar
- I: Inventário
- ESC: Pausa/Menu
- 1-6: Selecionar slot do inventário
"""

import pygame
from pygame.locals import *
from OpenGL.GL import *
from OpenGL.GLU import *
import numpy as np
import math
import sys

# Importar módulos do jogo
import config
from engine import Renderer, Camera, generate_cube, generate_plane
from world import WorldManager, Terrain
from entities import Player
from ui import UIManager, OptionsMenu


class Game:
    """Classe principal do jogo"""
    
    def __init__(self):
        # Inicializar Pygame
        pygame.init()
        pygame.display.set_caption(config.WINDOW_TITLE)
        
        # Configurar display OpenGL
        self.setup_display()
        
        # Criar renderizador
        settings = config.get_current_settings()
        self.renderer = Renderer(self.width, self.height)
        
        # Câmera (singleton pattern)
        Camera.instance = self.renderer.camera
        
        # Gerenciador do mundo
        self.world = WorldManager()
        
        # Jogador
        self.player = Player(position=(0.0, 10.0, 0.0))
        self.world.player = self.player  # Referência para inimigos
        
        # UI Manager
        self.ui = UIManager(self.width, self.height)
        self.options_menu = OptionsMenu(self.ui)
        self.show_options = False
        
        # Ciclo dia/noite
        self.time_of_day = 0.5  # Começa ao meio-dia
        self.day_timer = 0
        
        # Clock para FPS
        self.clock = pygame.time.Clock()
        self.fps = 0
        
        # Estado do mouse
        self.mouse_locked = False
        self.last_mouse_pos = (0, 0)
        
        # Geometria pré-gerada
        self.cube_mesh = None
        self.plane_mesh = None
        self.water_mesh = None
        
        # Variáveis de iluminação
        self.light_direction = [0, -1, 0.5]
        self.ambient_color = [0.3, 0.3, 0.4]
        self.light_color = [1.0, 0.95, 0.8]
        self.fog_color = list(config.FOG_COLOR_DAY)
        
        print("Jogo inicializado com sucesso!")
        print(f"Qualidade gráfica: {config.CURRENT_QUALITY}")
        print("Pressione F1 para ajuda")
        
    def setup_display(self):
        """Configura a janela e contexto OpenGL"""
        # Flags do OpenGL
        gl_flags = DOUBLEBUF | OPENGL | DepthComponent
        
        # MSAA se configurado
        if config.MSAA_SAMPLES > 0:
            gl_flags |= MULTISAMPLEBUF | MULTISAMPLE
            
        # Criar janela
        self.width = config.WINDOW_WIDTH
        self.height = config.WINDOW_HEIGHT
        
        pygame.display.set_mode((self.width, self.height), gl_flags)
        
        # Configurar VSync
        if config.VSYNC:
            # Nota: VSync pode não funcionar em todos os sistemas
            pass
            
    def generate_geometry(self):
        """Gera geometria básica reutilizável"""
        from engine import generate_cube, generate_plane
        
        # Cubo básico
        verts, norms, texs = generate_cube()
        self.cube_mesh = self.renderer.create_vao(verts, norms, texs)
        
        # Plano para terreno
        plane_size = config.WORLD_SIZE * config.TILE_SIZE
        verts, norms, texs = generate_plane(size=plane_size, subdivisions=config.WORLD_SIZE)
        self.plane_mesh = self.renderer.create_vao(verts, norms, texs)
        
        # Plano de água
        verts, norms, texs = generate_plane(size=plane_size * 1.5, subdivisions=config.WORLD_SIZE)
        self.water_mesh = self.renderer.create_vao(verts, norms, texs)
        
    def update_lighting(self):
        """Atualiza iluminação baseado no ciclo dia/noite"""
        # Calcular posição do sol/lua
        angle = self.time_of_day * 2 * math.pi - math.pi / 2
        
        self.light_direction[0] = math.cos(angle)
        self.light_direction[1] = math.sin(angle)
        self.light_direction[2] = 0.5
        
        # Cores baseadas na hora
        if 0.25 <= self.time_of_day < 0.5:
            # Dia
            self.ambient_color = [0.4, 0.4, 0.5]
            self.light_color = [1.0, 0.98, 0.9]
            self.fog_color = list(config.FOG_COLOR_DAY)
        elif 0.5 <= self.time_of_day < 0.75:
            # Entardecer
            t = (self.time_of_day - 0.5) / 0.25
            self.ambient_color = [0.3 + 0.1*t, 0.3 + 0.1*t, 0.4]
            self.light_color = [1.0, 0.6 - 0.2*t, 0.3]
            self.fog_color = [0.8 - 0.3*t, 0.5 - 0.2*t, 0.3]
        elif self.time_of_day >= 0.75 or self.time_of_day < 0.25:
            # Noite
            self.ambient_color = [0.05, 0.05, 0.1]
            self.light_color = [0.2, 0.2, 0.3]
            self.fog_color = list(config.FOG_COLOR_NIGHT)
        else:
            # Amanhecer
            t = (self.time_of_day + 0.75) % 1.0 / 0.25
            self.ambient_color = [0.05 + 0.35*t, 0.05 + 0.35*t, 0.1 + 0.4*t]
            self.light_color = [0.2 + 0.8*t, 0.3 + 0.3*t, 0.3 + 0.5*t]
            self.fog_color = [0.3 + 0.5*t, 0.2 + 0.3*t, 0.3 + 0.2*t]
            
        # Aplicar fog color
        self.renderer.set_fog_color(self.fog_color)
        
    def update(self, delta_time):
        """Atualiza lógica do jogo"""
        if not self.ui.game_started or self.ui.show_pause_menu or self.show_options:
            return
            
        # Atualizar tempo do dia
        self.day_timer += delta_time
        day_cycle = config.DAY_LENGTH_SECONDS
        self.time_of_day = (self.day_timer % day_cycle) / day_cycle
        
        # Atualizar iluminação
        self.update_lighting()
        
        # Atualizar jogador
        self.player.update(delta_time, self.world)
        
        # Atualizar mundo (inimigos, etc.)
        self.world.update(delta_time, self.time_of_day)
        
        # Verificar teclas numéricas para slots
        keys = pygame.key.get_pressed()
        for i in range(1, 7):
            if keys[getattr(pygame, f'K_{i}')]:
                self.player.selected_slot = i - 1
                
    def handle_events(self):
        """Processa eventos de entrada"""
        for event in pygame.event.get():
            if event.type == QUIT:
                return False
                
            elif event.type == KEYDOWN:
                if event.key == K_ESCAPE:
                    if self.ui.show_main_menu:
                        return False
                    elif self.show_options:
                        self.show_options = False
                    else:
                        self.ui.toggle_pause()
                        if self.ui.show_pause_menu:
                            pygame.mouse.set_visible(True)
                            pygame.event.set_grab(False)
                        elif self.mouse_locked:
                            pygame.mouse.set_visible(False)
                            pygame.event.set_grab(True)
                            
                elif event.key == K_i and self.ui.game_started and not self.ui.show_pause_menu:
                    self.ui.toggle_inventory()
                    
                elif event.key == K_e and self.ui.game_started:
                    self.interact()
                    
                elif event.key == K_F1:
                    self.show_help()
                    
                elif event.key == K_F2:
                    self.toggle_quality()
                    
            elif event.type == MOUSEBUTTONDOWN:
                if event.button == 1:  # Clique esquerdo
                    if self.ui.show_main_menu:
                        action = self.ui.handle_click(event.pos)
                        if action == "new_game":
                            self.start_new_game()
                        elif action == "options":
                            self.show_options = True
                        elif action == "quit":
                            return False
                    elif self.show_options:
                        result = self.options_menu.handle_click(event.pos)
                        if result == "back":
                            self.show_options = False
                        elif result == "quality_changed":
                            self.apply_quality_settings()
                            
            elif event.type == MOUSEMOTION:
                if self.mouse_locked and self.ui.game_started and not self.ui.show_pause_menu:
                    # Movimento do mouse controla a câmera
                    dx, dy = event.rel
                    self.renderer.camera.look(dx, dy)
                    
            elif event.type == VIDEORESIZE:
                # Redimensionar janela
                self.width, self.height = event.w, event.h
                self.renderer.resize(self.width, self.height)
                self.ui.screen_width = self.width
                self.ui.screen_height = self.height
                
        # Capturar mouse durante o jogo
        if self.ui.game_started and not self.ui.show_pause_menu and not self.show_options:
            if not self.mouse_locked:
                pygame.mouse.set_visible(False)
                pygame.event.set_grab(True)
                self.mouse_locked = True
        else:
            if self.mouse_locked:
                pygame.mouse.set_visible(True)
                pygame.event.set_grab(False)
                self.mouse_locked = False
                
        return True
        
    def interact(self):
        """Interage com objetos próximos"""
        # Verificar recursos próximos
        for resource in self.world.resources:
            dist = self.player.position.distance_to(resource.position)
            if dist < 3.0:
                if self.player.harvest_resource(resource):
                    print(f"Coletou {resource.resource_type}")
                break
                
    def show_help(self):
        """Mostra ajuda no console"""
        help_text = """
        === CONTROLES ===
        WASD - Mover
        Mouse - Olhar
        SHIFT - Correr
        ESPAÇO - Pular
        E - Interagir/Coletar
        I - Inventário
        ESC - Pausa/Menu
        1-6 - Selecionar slot
        F1 - Esta ajuda
        F2 - Alternar qualidade gráfica
        
        === SOBREVIVÊNCIA ===
        - Mantenha fome e sede acima de 50%
        - Colete recursos (madeira, pedra, comida)
        - Construa abrigo para proteção
        - Cuidado com zumbis e criaturas noturnas!
        """
        print(help_text)
        
    def toggle_quality(self):
        """Alterna qualidade gráfica"""
        qualities = ["low", "medium", "high"]
        current_idx = qualities.index(config.CURRENT_QUALITY)
        next_idx = (current_idx + 1) % len(qualities)
        config.set_quality(qualities[next_idx])
        print(f"Qualidade alterada para: {config.CURRENT_QUALITY}")
        self.apply_quality_settings()
        
    def apply_quality_settings(self):
        """Aplica configurações de qualidade"""
        settings = config.get_current_settings()
        self.renderer.fog_enabled = settings["fog_enabled"]
        self.renderer.shadow_enabled = settings["shadow_enabled"]
        
        if settings["fog_enabled"]:
            glEnable(GL_FOG)
        else:
            glDisable(GL_FOG)
            
        print(f"Configurações aplicadas: {config.CURRENT_QUALITY}")
        
    def start_new_game(self):
        """Inicia novo jogo"""
        self.ui.start_game()
        self.generate_geometry()
        
        # Resetar jogador
        self.player = Player(position=(0.0, 10.0, 0.0))
        self.world.player = self.player
        
        # Resetar mundo
        self.world = WorldManager()
        self.world.player = self.player
        
        print("Novo jogo iniciado!")
        
    def render_terrain(self):
        """Renderiza o terreno"""
        shader = self.renderer.basic_shader
        shader.use()
        
        # Configurar matrizes
        view_matrix = self.renderer.camera.get_view_matrix()
        proj_matrix = self.renderer.camera.get_projection_matrix(self.renderer.aspect_ratio)
        
        shader.set_uniform("view", view_matrix)
        shader.set_uniform("projection", proj_matrix)
        shader.set_uniform("cameraPos", tuple(self.renderer.camera.position))
        shader.set_uniform("lightDir", self.light_direction)
        shader.set_uniform("lightColor", self.light_color)
        shader.set_uniform("ambientColor", self.ambient_color)
        shader.set_uniform("fogColor", self.fog_color)
        shader.set_uniform("fogDensity", config.FOG_DENSITY)
        shader.set_uniform("fogGradient", 2.0)
        shader.set_uniform("useTexture", False)
        
        # Renderizar cada quadrante do terreno com cor baseada no bioma
        terrain = self.world.terrain
        tile_size = terrain.tile_size
        
        biome_colors = {
            0: (0.0, 0.3, 0.6),      # Água
            1: (0.76, 0.7, 0.5),     # Areia
            2: (0.76, 0.6, 0.3),     # Deserto
            3: (0.2, 0.6, 0.2),      # Grama
            4: (0.1, 0.5, 0.1)       # Floresta
        }
        
        for x in range(terrain.world_size):
            for z in range(terrain.world_size):
                biome = terrain.biomes[x, z]
                height = terrain.heights[x, z] * 5
                
                world_x = (x - terrain.world_size / 2) * tile_size
                world_z = (z - terrain.world_size / 2) * tile_size
                
                # Criar modelo matrix para este tile
                model_matrix = np.identity(4, dtype=np.float32)
                model_matrix[0, 3] = world_x
                model_matrix[1, 3] = height
                model_matrix[2, 3] = world_z
                model_matrix[0, 0] = tile_size
                model_matrix[2, 2] = tile_size
                
                shader.set_uniform("model", model_matrix)
                shader.set_uniform("color", biome_colors.get(biome, (0.5, 0.5, 0.5)))
                
                # Desenhar plano simples
                glBindVertexArray(self.plane_mesh["vao"])
                glDrawArrays(GL_TRIANGLES, 0, 6)  # 2 triângulos por quad
                
        glBindVertexArray(0)
        
    def render_water(self):
        """Renderiza a água"""
        settings = config.get_current_settings()
        if settings["water_quality"] == "basic":
            return
            
        shader = self.renderer.water_shader
        shader.use()
        
        view_matrix = self.renderer.camera.get_view_matrix()
        proj_matrix = self.renderer.camera.get_projection_matrix(self.renderer.aspect_ratio)
        
        shader.set_uniform("view", view_matrix)
        shader.set_uniform("projection", proj_matrix)
        shader.set_uniform("cameraPos", tuple(self.renderer.camera.position))
        shader.set_uniform("lightDir", self.light_direction)
        shader.set_uniform("lightColor", self.light_color)
        shader.set_uniform("ambientColor", self.ambient_color)
        shader.set_uniform("fogColor", self.fog_color)
        shader.set_uniform("fogDensity", config.FOG_DENSITY)
        shader.set_uniform("fogGradient", 2.0)
        shader.set_uniform("time", pygame.time.get_ticks() / 1000.0)
        
        # Cor da água
        water_color = (0.0, 0.4, 0.6)
        alpha = 0.6 if settings["water_quality"] == "high" else 0.4
        shader.set_uniform("waterColor", water_color)
        shader.set_uniform("alpha", alpha)
        
        # Modelo matrix para água (plano no nível da água)
        model_matrix = np.identity(4, dtype=np.float32)
        model_matrix[1, 3] = config.WATER_LEVEL * 5  # Nível da água
        scale = config.WORLD_SIZE * config.TILE_SIZE
        model_matrix[0, 0] = scale
        model_matrix[2, 2] = scale
        
        shader.set_uniform("model", model_matrix)
        
        glBindVertexArray(self.water_mesh["vao"])
        glDrawArrays(GL_TRIANGLES, 0, self.water_mesh["index_count"])
        glBindVertexArray(0)
        
    def render_objects(self):
        """Renderiza objetos do mundo (árvores, recursos, construções)"""
        shader = self.renderer.basic_shader
        shader.use()
        
        view_matrix = self.renderer.camera.get_view_matrix()
        proj_matrix = self.renderer.camera.get_projection_matrix(self.renderer.aspect_ratio)
        
        shader.set_uniform("view", view_matrix)
        shader.set_uniform("projection", proj_matrix)
        shader.set_uniform("cameraPos", tuple(self.renderer.camera.position))
        shader.set_uniform("lightDir", self.light_direction)
        shader.set_uniform("lightColor", self.light_color)
        shader.set_uniform("ambientColor", self.ambient_color)
        shader.set_uniform("fogColor", self.fog_color)
        shader.set_uniform("fogDensity", config.FOG_DENSITY)
        shader.set_uniform("fogGradient", 2.0)
        shader.set_uniform("useTexture", False)
        
        # Renderizar árvores
        for obj in self.world.objects:
            # Frustum culling simplificado
            dist = self.renderer.camera.position.distance_to(obj.position)
            max_dist = config.get_current_settings()["max_draw_distance"]
            if dist > max_dist:
                continue
                
            # LOD
            lod_level = self.renderer.calculate_lod_level(dist)
            
            # Criar matriz de modelo
            model_matrix = np.identity(4, dtype=np.float32)
            model_matrix[0, 3] = obj.position.x
            model_matrix[1, 3] = obj.position.y
            model_matrix[2, 3] = obj.position.z
            
            if hasattr(obj, 'height'):
                # Árvore
                model_matrix[1, 1] = obj.height
                model_matrix[0, 0] = obj.trunk_radius * 2
                model_matrix[2, 2] = obj.trunk_radius * 2
                
                shader.set_uniform("model", model_matrix)
                shader.set_uniform("color", (0.4, 0.25, 0.1))  # Marrom tronco
                
                # Tronco
                mesh_data = obj.get_mesh_data(self.renderer)
                trunk_mesh = self.renderer.create_vao(
                    mesh_data["trunk"]["vertices"],
                    mesh_data["trunk"]["normals"],
                    mesh_data["trunk"]["tex_coords"]
                )
                glBindVertexArray(trunk_mesh["vao"])
                glDrawArrays(GL_TRIANGLES, 0, trunk_mesh["index_count"])
                
                # Copa
                model_matrix[1, 3] = obj.position.y + obj.height
                model_matrix[0, 0] = obj.crown_radius * 2
                model_matrix[1, 1] = obj.crown_radius * 2
                model_matrix[2, 2] = obj.crown_radius * 2
                shader.set_uniform("model", model_matrix)
                shader.set_uniform("color", (0.1, 0.5, 0.1))  # Verde copa
                
                crown_mesh = self.renderer.create_vao(
                    mesh_data["crown"]["vertices"],
                    mesh_data["crown"]["normals"],
                    mesh_data["crown"]["tex_coords"]
                )
                glBindVertexArray(crown_mesh["vao"])
                glDrawArrays(GL_TRIANGLES, 0, crown_mesh["index_count"])
                
            elif hasattr(obj, 'scale'):
                # Recurso
                model_matrix[0, 0] = obj.scale
                model_matrix[1, 1] = obj.scale
                model_matrix[2, 2] = obj.scale
                
                shader.set_uniform("model", model_matrix)
                
                # Cor baseada no tipo
                if obj.resource_type == "stone":
                    color = (0.5, 0.5, 0.5)
                elif obj.resource_type == "food":
                    color = (0.8, 0.2, 0.2)
                else:
                    color = (0.5, 0.3, 0.1)
                    
                shader.set_uniform("color", color)
                
                glBindVertexArray(self.cube_mesh["vao"])
                glDrawArrays(GL_TRIANGLES, 0, self.cube_mesh["index_count"])
                
        glBindVertexArray(0)
        
    def render_enemies(self):
        """Renderiza inimigos"""
        shader = self.renderer.basic_shader
        shader.use()
        
        view_matrix = self.renderer.camera.get_view_matrix()
        proj_matrix = self.renderer.camera.get_projection_matrix(self.renderer.aspect_ratio)
        
        shader.set_uniform("view", view_matrix)
        shader.set_uniform("projection", proj_matrix)
        shader.set_uniform("cameraPos", tuple(self.renderer.camera.position))
        shader.set_uniform("lightDir", self.light_direction)
        shader.set_uniform("lightColor", self.light_color)
        shader.set_uniform("ambientColor", self.ambient_color)
        shader.set_uniform("fogColor", self.fog_color)
        shader.set_uniform("fogDensity", config.FOG_DENSITY)
        shader.set_uniform("fogGradient", 2.0)
        shader.set_uniform("useTexture", False)
        
        for enemy in self.world.enemies:
            if not hasattr(enemy, 'active') or not enemy.active:
                continue
                
            dist = self.renderer.camera.position.distance_to(enemy.position)
            if dist > config.get_current_settings()["max_draw_distance"]:
                continue
                
            model_matrix = np.identity(4, dtype=np.float32)
            model_matrix[0, 3] = enemy.position.x
            model_matrix[1, 3] = enemy.position.y
            model_matrix[2, 3] = enemy.position.z
            
            # Escala baseada no tipo
            if enemy.enemy_type == "night_creature":
                model_matrix[0, 0] = 0.6
                model_matrix[1, 1] = 0.8
                model_matrix[2, 2] = 0.6
                shader.set_uniform("color", (0.3, 0.1, 0.4))  # Roxo
            else:
                model_matrix[0, 0] = 0.7
                model_matrix[1, 1] = 1.8
                model_matrix[2, 2] = 0.5
                shader.set_uniform("color", (0.2, 0.5, 0.2))  # Verde zumbi
                
            shader.set_uniform("model", model_matrix)
            
            glBindVertexArray(self.cube_mesh["vao"])
            glDrawArrays(GL_TRIANGLES, 0, self.cube_mesh["index_count"])
            
        glBindVertexArray(0)
        
    def render_skybox(self):
        """Renderiza céu com gradiente dinâmico"""
        shader = self.renderer.skybox_shader
        shader.use()
        
        view_matrix = self.renderer.camera.get_view_matrix()
        proj_matrix = self.renderer.camera.get_projection_matrix(self.renderer.aspect_ratio)
        
        shader.set_uniform("view", view_matrix)
        shader.set_uniform("projection", proj_matrix)
        shader.set_uniform("timeOfDay", self.time_of_day)
        
        # Skybox simples (cubo grande)
        skybox_verts = np.array([
            -1, -1, -1,   1, -1, -1,   1,  1, -1,
            -1, -1, -1,   1,  1, -1,  -1,  1, -1,
            -1, -1,  1,   1, -1,  1,   1,  1,  1,
            -1, -1,  1,   1,  1,  1,  -1,  1,  1,
            -1,  1, -1,   1,  1, -1,   1,  1,  1,
            -1,  1, -1,   1,  1,  1,  -1,  1,  1,
            -1, -1, -1,   1, -1, -1,   1, -1,  1,
            -1, -1, -1,   1, -1,  1,  -1, -1,  1,
            -1, -1, -1,  -1,  1, -1,  -1,  1,  1,
            -1, -1, -1,  -1,  1,  1,  -1, -1,  1,
             1, -1, -1,   1,  1, -1,   1,  1,  1,
             1, -1, -1,   1,  1,  1,   1, -1,  1,
        ], dtype=np.float32)
        
        skybox_norms = np.zeros_like(skybox_verts)
        skybox_texs = np.zeros(len(skybox_verts) // 3 * 2, dtype=np.float32)
        
        # Criar VAO temporário
        vao_data = self.renderer.create_vao(skybox_verts, skybox_norms, skybox_texs)
        
        glBindVertexArray(vao_data["vao"])
        glDrawArrays(GL_TRIANGLES, 0, vao_data["index_count"])
        glBindVertexArray(0)
        
        # Limpar buffer de profundidade após skybox
        glClear(GL_DEPTH_BUFFER_BIT)
        
    def render(self):
        """Renderiza o frame"""
        self.renderer.clear()
        
        # Skybox primeiro
        self.render_skybox()
        
        # Terreno
        self.render_terrain()
        
        # Água
        self.render_water()
        
        # Objetos
        self.render_objects()
        
        # Inimigos
        self.render_enemies()
        
        # UI
        self.ui.draw(
            pygame.display.get_surface(),
            self.player,
            self.time_of_day,
            self.fps
        )
        
        # Opções menu
        if self.show_options:
            self.options_menu.draw(pygame.display.get_surface())
            
        pygame.display.flip()
        
    def run(self):
        """Loop principal do jogo"""
        running = True
        
        print("=" * 50)
        print("DESERT ISLAND SURVIVAL")
        print("=" * 50)
        print("Bem-vindo à ilha deserta!")
        print("Pressione F1 para ver os controles")
        print("=" * 50)
        
        while running:
            # Delta time
            delta_time = self.clock.tick(60) / 1000.0
            self.fps = int(1 / delta_time) if delta_time > 0 else 0
            
            # Eventos
            running = self.handle_events()
            
            # Update
            self.update(delta_time)
            
            # Render
            self.render()
            
        pygame.quit()
        sys.exit()


def main():
    """Função principal"""
    try:
        game = Game()
        game.run()
    except Exception as e:
        print(f"Erro fatal: {e}")
        import traceback
        traceback.print_exc()
        pygame.quit()
        sys.exit(1)


if __name__ == "__main__":
    main()
