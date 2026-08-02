"""
Módulo UI - HUD, Inventário e Menus
"""

import pygame
import math

import config


class UIManager:
    """Gerencia toda a interface do usuário"""
    
    def __init__(self, screen_width, screen_height):
        self.screen_width = screen_width
        self.screen_height = screen_height
        
        # Fontes
        pygame.font.init()
        self.font_small = pygame.font.Font(None, 24)
        self.font_medium = pygame.font.Font(None, 36)
        self.font_large = pygame.font.Font(None, 72)
        
        # Estado da UI
        self.show_inventory = False
        self.show_pause_menu = False
        self.show_main_menu = True
        self.game_started = False
        
        # Cores
        self.color_white = (255, 255, 255)
        self.color_black = (0, 0, 0)
        self.color_red = (255, 50, 50)
        self.color_green = (50, 255, 50)
        self.color_blue = (50, 100, 255)
        self.color_orange = (255, 165, 0)
        self.color_brown = (139, 90, 43)
        self.color_gray = (128, 128, 128)
        self.color_dark = (30, 30, 30)
        self.color_semi_transparent = (0, 0, 0, 150)
        
        # Crosshair
        self.crosshair_size = 10
        
    def draw(self, screen, player, time_of_day, fps=0):
        """Desenha toda a UI"""
        if self.show_main_menu:
            self.draw_main_menu(screen)
            return
            
        if not self.game_started:
            return
            
        # HUD sempre visível durante o jogo
        self.draw_crosshair(screen)
        self.draw_status_bars(screen, player)
        self.draw_hotbar(screen, player)
        self.draw_info(screen, time_of_day, fps)
        
        # Menus sobrepostos
        if self.show_inventory:
            self.draw_inventory(screen, player)
            
        if self.show_pause_menu:
            self.draw_pause_menu(screen)
            
    def draw_crosshair(self, screen):
        """Desenha mira no centro da tela"""
        center_x = self.screen_width // 2
        center_y = self.screen_height // 2
        
        # Linha horizontal
        pygame.draw.line(screen, self.color_white, 
                        (center_x - self.crosshair_size, center_y),
                        (center_x + self.crosshair_size, center_y), 2)
        # Linha vertical
        pygame.draw.line(screen, self.color_white,
                        (center_x, center_y - self.crosshair_size),
                        (center_x, center_y + self.crosshair_size), 2)
                        
    def draw_status_bars(self, screen, player):
        """Desenha barras de vida, fome e sede"""
        bar_width = 200
        bar_height = 20
        margin = 10
        start_x = margin
        start_y = self.screen_height - margin - bar_height * 3 - 10
        
        # Vida
        self.draw_bar(screen, start_x, start_y, bar_width, bar_height,
                     player.health, config.MAX_HEALTH, self.color_red, "Vida")
        
        # Fome
        self.draw_bar(screen, start_x, start_y + bar_height + 5, bar_width, bar_height,
                     player.hunger, config.MAX_HUNGER, self.color_orange, "Fome")
                     
        # Sede
        self.draw_bar(screen, start_x, start_y + (bar_height + 5) * 2, bar_width, bar_height,
                     player.thirst, config.MAX_THIRST, self.color_blue, "Sede")
                     
    def draw_bar(self, screen, x, y, width, height, current, maximum, color, label=""):
        """Desenha uma barra de status"""
        # Fundo
        pygame.draw.rect(screen, self.color_dark, (x, y, width, height))
        
        # Preenchimento
        fill_width = int((current / maximum) * width) if maximum > 0 else 0
        pygame.draw.rect(screen, color, (x, y, fill_width, height))
        
        # Borda
        pygame.draw.rect(screen, self.color_white, (x, y, width, height), 2)
        
        # Texto
        if label:
            text = self.font_small.render(f"{label}: {int(current)}/{int(maximum)}", True, self.color_white)
            screen.blit(text, (x + 5, y + 2))
            
    def draw_hotbar(self, screen, player):
        """Desenha hotbar de inventário rápido"""
        slot_size = 50
        margin = 10
        total_width = slot_size * config.MAX_INVENTORY_SLOTS + margin * (config.MAX_INVENTORY_SLOTS - 1)
        start_x = (self.screen_width - total_width) // 2
        start_y = self.screen_height - slot_size - margin
        
        for i in range(config.MAX_INVENTORY_SLOTS):
            x = start_x + i * (slot_size + margin)
            
            # Slot background
            color = self.color_gray
            if i == player.selected_slot:
                color = self.color_white
                
            pygame.draw.rect(screen, color, (x, start_y, slot_size, slot_size), 3)
            
            # Item
            slot = player.inventory[i]
            if slot["item"]:
                item_color = config.RESOURCE_TYPES.get(slot["item"], {}).get("color", self.color_white)
                pygame.draw.rect(screen, item_color, (x + 5, start_y + 5, slot_size - 10, slot_size - 10))
                
                # Quantidade
                if slot["amount"] > 1:
                    text = self.font_small.render(str(slot["amount"]), True, self.color_white)
                    screen.blit(text, (x + slot_size - 20, start_y + slot_size - 20))
                    
    def draw_inventory(self, screen, player):
        """Desenha tela de inventário completa"""
        # Fundo semi-transparente
        overlay = pygame.Surface((self.screen_width, self.screen_height))
        overlay.fill(self.color_dark)
        overlay.set_alpha(200)
        screen.blit(overlay, (0, 0))
        
        # Caixa de inventário
        inv_width = 400
        inv_height = 300
        inv_x = (self.screen_width - inv_width) // 2
        inv_y = (self.screen_height - inv_height) // 2
        
        pygame.draw.rect(screen, self.color_gray, (inv_x, inv_y, inv_width, inv_height))
        pygame.draw.rect(screen, self.color_white, (inv_x, inv_y, inv_width, inv_height), 3)
        
        # Título
        title = self.font_medium.render("Inventário", True, self.color_white)
        screen.blit(title, (inv_x + 10, inv_y + 10))
        
        # Slots
        slot_size = 50
        margin = 5
        slots_per_row = 6
        start_x = inv_x + 20
        start_y = inv_y + 60
        
        for i, slot in enumerate(player.inventory):
            row = i // slots_per_row
            col = i % slots_per_row
            
            x = start_x + col * (slot_size + margin)
            y = start_y + row * (slot_size + margin)
            
            # Slot background
            pygame.draw.rect(screen, self.color_dark, (x, y, slot_size, slot_size))
            pygame.draw.rect(screen, self.color_white, (x, y, slot_size, slot_size), 2)
            
            # Item
            if slot["item"]:
                item_color = config.RESOURCE_TYPES.get(slot["item"], {}).get("color", self.color_white)
                pygame.draw.rect(screen, item_color, (x + 5, y + 5, slot_size - 10, slot_size - 10))
                
                if slot["amount"] > 1:
                    text = self.font_small.render(str(slot["amount"]), True, self.color_white)
                    screen.blit(text, (x + slot_size - 20, y + slot_size - 20))
                    
        # Instruções
        hint = self.font_small.render("ESC para fechar", True, self.color_white)
        screen.blit(hint, (inv_x + 10, inv_y + inv_height - 30))
        
    def draw_info(self, screen, time_of_day, fps):
        """Desenha informações diversas (FPS, hora, etc.)"""
        margin = 10
        
        # FPS
        fps_text = self.font_small.render(f"FPS: {int(fps)}", True, self.color_white)
        screen.blit(fps_text, (self.screen_width - margin - 100, margin))
        
        # Hora do dia
        hour = int(time_of_day * 24)
        minute = int((time_of_day * 24 - hour) * 60)
        time_str = f"{hour:02d}:{minute:02d}"
        
        # Determinar período do dia
        if 0.25 <= time_of_day < 0.5:
            period = "Dia"
        elif 0.5 <= time_of_day < 0.75:
            period = "Tarde"
        elif time_of_day >= 0.75 or time_of_day < 0.25:
            period = "Noite"
        else:
            period = "Manhã"
            
        time_text = self.font_small.render(f"{period} - {time_str}", True, self.color_white)
        screen.blit(time_text, (margin, margin))
        
    def draw_main_menu(self, screen):
        """Desenha menu principal"""
        # Fundo gradiente
        screen.fill((30, 50, 80))
        
        # Título
        title = self.font_large.render("DESERT ISLAND SURVIVAL", True, self.color_white)
        title_rect = title.get_rect(center=(self.screen_width // 2, 150))
        screen.blit(title, title_rect)
        
        # Subtítulo
        subtitle = self.font_medium.render("Sobrevivência Pós-Apocalíptica", True, self.color_orange)
        subtitle_rect = subtitle.get_rect(center=(self.screen_width // 2, 220))
        screen.blit(subtitle, subtitle_rect)
        
        # Botões
        button_width = 250
        button_height = 50
        button_x = (self.screen_width - button_width) // 2
        button_y = 300
        
        # Novo Jogo
        self.draw_button(screen, button_x, button_y, button_width, button_height, 
                        "Novo Jogo", self.color_green)
        
        # Opções
        self.draw_button(screen, button_x, button_y + 70, button_width, button_height,
                        "Opções", self.color_blue)
                        
        # Sair
        self.draw_button(screen, button_x, button_y + 140, button_width, button_height,
                        "Sair", self.color_red)
                        
        # Instruções
        controls = [
            "WASD - Mover",
            "Mouse - Olhar",
            "SHIFT - Correr",
            "E - Interagir",
            "I - Inventário",
            "ESC - Pausa"
        ]
        
        y_offset = 500
        for control in controls:
            text = self.font_small.render(control, True, self.color_white)
            text_rect = text.get_rect(center=(self.screen_width // 2, y_offset))
            screen.blit(text, text_rect)
            y_offset += 25
            
    def draw_button(self, screen, x, y, width, height, text, color):
        """Desenha um botão interativo"""
        # Verificar hover
        mouse_pos = pygame.mouse.get_pos()
        hovered = x <= mouse_pos[0] <= x + width and y <= mouse_pos[1] <= y + height
        
        # Cor mais clara se hover
        button_color = tuple(min(c + 30, 255) for c in color) if hovered else color
        
        pygame.draw.rect(screen, button_color, (x, y, width, height))
        pygame.draw.rect(screen, self.color_white, (x, y, width, height), 2)
        
        # Texto centralizado
        text_surface = self.font_medium.render(text, True, self.color_white)
        text_rect = text_surface.get_rect(center=(x + width // 2, y + height // 2))
        screen.blit(text_surface, text_rect)
        
    def draw_pause_menu(self, screen):
        """Desenha menu de pausa"""
        # Fundo semi-transparente
        overlay = pygame.Surface((self.screen_width, self.screen_height))
        overlay.fill(self.color_dark)
        overlay.set_alpha(180)
        screen.blit(overlay, (0, 0))
        
        # Título
        title = self.font_large.render("PAUSE", True, self.color_white)
        title_rect = title.get_rect(center=(self.screen_width // 2, 200))
        screen.blit(title, title_rect)
        
        # Opções
        button_width = 200
        button_height = 50
        button_x = (self.screen_width - button_width) // 2
        
        self.draw_button(screen, button_x, 300, button_width, button_height,
                        "Continuar", self.color_green)
        self.draw_button(screen, button_x, 370, button_width, button_height,
                        "Opções", self.color_blue)
        self.draw_button(screen, button_x, 440, button_width, button_height,
                        "Menu Principal", self.color_orange)
                         
    def handle_click(self, pos):
        """Processa cliques na UI"""
        if self.show_main_menu:
            button_width = 250
            button_height = 50
            button_x = (self.screen_width - button_width) // 2
            
            # Verificar botões
            if button_x <= pos[0] <= button_x + button_width:
                if 300 <= pos[1] <= 350:
                    return "new_game"
                elif 370 <= pos[1] <= 420:
                    return "options"
                elif 440 <= pos[1] <= 490:
                    return "quit"
                    
        return None
        
    def toggle_inventory(self):
        """Alterna visibilidade do inventário"""
        self.show_inventory = not self.show_inventory
        self.show_pause_menu = False
        
    def toggle_pause(self):
        """Alterna menu de pausa"""
        if self.show_main_menu:
            return
        self.show_pause_menu = not self.show_pause_menu
        self.show_inventory = False
        
    def start_game(self):
        """Inicia o jogo"""
        self.game_started = True
        self.show_main_menu = False
        
    def return_to_menu(self):
        """Retorna ao menu principal"""
        self.show_main_menu = True
        self.game_started = False
        self.show_inventory = False
        self.show_pause_menu = False


class OptionsMenu:
    """Menu de opções do jogo"""
    
    def __init__(self, ui_manager):
        self.ui = ui_manager
        self.current_quality = config.CURRENT_QUALITY
        self.quality_options = ["low", "medium", "high"]
        
    def draw(self, screen):
        """Desenha menu de opções"""
        overlay = pygame.Surface((self.ui.screen_width, self.ui.screen_height))
        overlay.fill(self.ui.color_dark)
        overlay.set_alpha(200)
        screen.blit(overlay, (0, 0))
        
        # Título
        title = self.ui.font_large.render("OPÇÕES", True, self.ui.color_white)
        title_rect = title.get_rect(center=(self.ui.screen_width // 2, 100))
        screen.blit(title, title_rect)
        
        # Qualidade gráfica
        quality_label = self.ui.font_medium.render(f"Qualidade: {self.current_quality.upper()}", True, self.ui.color_white)
        quality_rect = quality_label.get_rect(center=(self.ui.screen_width // 2, 200))
        screen.blit(quality_label, quality_rect)
        
        # Botões de qualidade
        button_width = 150
        button_height = 40
        spacing = 170
        start_x = (self.ui.screen_width - (button_width * 3 + spacing * 2)) // 2
        
        for i, quality in enumerate(self.quality_options):
            color = self.ui.color_green if quality == self.current_quality else self.ui.color_gray
            x = start_x + i * (button_width + spacing)
            self.draw_button(screen, x, 250, button_width, button_height, 
                           quality.capitalize(), color)
                           
        # Voltar
        self.draw_button(screen, (self.ui.screen_width - 200) // 2, 400, 200, 50,
                        "Voltar", self.ui.color_blue)
                        
    def draw_button(self, screen, x, y, width, height, text, color):
        """Desenha botão"""
        mouse_pos = pygame.mouse.get_pos()
        hovered = x <= mouse_pos[0] <= x + width and y <= mouse_pos[1] <= y + height
        button_color = tuple(min(c + 30, 255) for c in color) if hovered else color
        
        pygame.draw.rect(screen, button_color, (x, y, width, height))
        pygame.draw.rect(screen, self.ui.color_white, (x, y, width, height), 2)
        
        text_surface = self.ui.font_medium.render(text, True, self.ui.color_white)
        text_rect = text_surface.get_rect(center=(x + width // 2, y + height // 2))
        screen.blit(text_surface, text_rect)
        
    def handle_click(self, pos):
        """Processa cliques"""
        button_width = 150
        button_height = 40
        spacing = 170
        start_x = (self.ui.screen_width - (button_width * 3 + spacing * 2)) // 2
        
        for i, quality in enumerate(self.quality_options):
            x = start_x + i * (button_width + spacing)
            if x <= pos[0] <= x + button_width and 250 <= pos[1] <= 290:
                config.set_quality(quality)
                self.current_quality = quality
                return "quality_changed"
                
        # Voltar
        if (self.ui.screen_width - 200) // 2 <= pos[0] <= (self.ui.screen_width + 200) // 2:
            if 400 <= pos[1] <= 450:
                return "back"
                
        return None
