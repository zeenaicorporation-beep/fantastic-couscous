"""
Módulo Engine - Renderizador, Câmera e Shaders
"""

import pygame
from pygame.math import Vector3
import numpy as np
from OpenGL.GL import *
from OpenGL.GLU import *
import math

import config


class Camera:
    """Câmera em primeira pessoa com controles FPS-style"""
    
    def __init__(self, position=(0.0, 2.0, 0.0)):
        self.position = Vector3(position)
        self.front = Vector3(0, 0, -1)
        self.up = Vector3(0, 1, 0)
        self.right = Vector3(1, 0, 0)
        self.yaw = -90.0
        self.pitch = 0.0
        self.sensitivity = config.PLAYER_SENSITIVITY
        self.fov = config.FOV
        
    def update_vectors(self):
        """Atualiza os vetores de direção baseado em yaw e pitch"""
        yaw_rad = math.radians(self.yaw)
        pitch_rad = math.radians(self.pitch)
        
        self.front.x = math.cos(yaw_rad) * math.cos(pitch_rad)
        self.front.y = math.sin(pitch_rad)
        self.front.z = -math.sin(yaw_rad) * math.cos(pitch_rad)
        self.front.normalize_ip()
        
        self.right = self.front.cross(self.up)
        self.right.normalize_ip()
        
    def look(self, x_offset, y_offset):
        """Rotaciona a câmera baseado no movimento do mouse"""
        self.yaw += x_offset * self.sensitivity * 100
        self.pitch -= y_offset * self.sensitivity * 100
        
        # Limitar pitch para evitar flip
        self.pitch = max(-89.0, min(89.0, self.pitch))
        self.update_vectors()
        
    def move(self, direction, delta_time, speed=None):
        """Move a câmera na direção especificada"""
        if speed is None:
            speed = config.PLAYER_SPEED
            
        velocity = speed * delta_time
        
        if direction == "forward":
            self.position += self.front * velocity
        elif direction == "backward":
            self.position -= self.front * velocity
        elif direction == "left":
            self.position -= self.right * velocity
        elif direction == "right":
            self.position += self.right * velocity
            
    def get_view_matrix(self):
        """Retorna a matriz de visão"""
        target = self.position + self.front
        return self.look_at(self.position, target, self.up)
    
    @staticmethod
    def look_at(eye, target, up):
        """Cria matriz lookAt manualmente"""
        z_axis = eye - target
        z_axis.normalize_ip()
        x_axis = up.cross(z_axis)
        x_axis.normalize_ip()
        y_axis = z_axis.cross(x_axis)
        
        matrix = np.array([
            [x_axis.x, y_axis.x, z_axis.x, 0],
            [x_axis.y, y_axis.y, z_axis.y, 0],
            [x_axis.z, y_axis.z, z_axis.z, 0],
            [-x_axis.dot(eye), -y_axis.dot(eye), -z_axis.dot(eye), 1]
        ], dtype=np.float32)
        
        return matrix.flatten()
    
    def get_projection_matrix(self, aspect_ratio):
        """Retorna a matriz de projeção perspectiva"""
        fov_rad = math.radians(self.fov)
        top = math.tan(fov_rad / 2) * config.NEAR_PLANE
        bottom = -top
        right = top * aspect_ratio
        left = -right
        
        matrix = np.zeros((4, 4), dtype=np.float32)
        matrix[0, 0] = (2 * config.NEAR_PLANE) / (right - left)
        matrix[1, 1] = (2 * config.NEAR_PLANE) / (top - bottom)
        matrix[0, 2] = (right + left) / (right - left)
        matrix[1, 2] = (top + bottom) / (top - bottom)
        matrix[2, 2] = -(config.FAR_PLANE + config.NEAR_PLANE) / (config.FAR_PLANE - config.NEAR_PLANE)
        matrix[2, 3] = -(2 * config.FAR_PLANE * config.NEAR_PLANE) / (config.FAR_PLANE - config.NEAR_PLANE)
        matrix[3, 2] = -1
        
        return matrix.flatten()


class ShaderProgram:
    """Gerenciador de programas de shader OpenGL"""
    
    def __init__(self, vertex_source, fragment_source):
        self.program = glCreateProgram()
        
        # Compilar shaders
        vertex_shader = self.compile_shader(GL_VERTEX_SHADER, vertex_source)
        fragment_shader = self.compile_shader(GL_FRAGMENT_SHADER, fragment_source)
        
        # Linkar programa
        glAttachShader(self.program, vertex_shader)
        glAttachShader(self.program, fragment_shader)
        glLinkProgram(self.program)
        
        # Verificar erros
        if not glGetProgramiv(self.program, GL_LINK_STATUS):
            raise RuntimeError(f"Erro ao linkar shader: {glGetProgramInfoLog(self.program)}")
        
        # Limpar shaders compilados
        glDeleteShader(vertex_shader)
        glDeleteShader(fragment_shader)
        
        # Cache de localizações de uniforms
        self.uniform_cache = {}
        
    def compile_shader(self, shader_type, source):
        """Compila um shader individual"""
        shader = glCreateShader(shader_type)
        glShaderSource(shader, source)
        glCompileShader(shader)
        
        if not glGetShaderiv(shader, GL_COMPILE_STATUS):
            raise RuntimeError(f"Erro ao compilar shader: {glGetShaderInfoLog(shader)}")
        
        return shader
    
    def use(self):
        """Ativa o programa de shader"""
        glUseProgram(self.program)
        
    def set_uniform(self, name, value):
        """Define um uniform no shader"""
        location = self.get_uniform_location(name)
        if location is None:
            return
            
        if isinstance(value, int):
            glUniform1i(location, value)
        elif isinstance(value, float):
            glUniform1f(location, value)
        elif isinstance(value, tuple) and len(value) == 2:
            glUniform2f(location, *value)
        elif isinstance(value, tuple) and len(value) == 3:
            glUniform3f(location, *value)
        elif isinstance(value, tuple) and len(value) == 4:
            glUniform4f(location, *value)
        elif isinstance(value, np.ndarray):
            if value.shape == (4, 4):
                glUniformMatrix4fv(location, 1, GL_FALSE, value.flatten())
            elif value.shape == (3, 3):
                glUniformMatrix3fv(location, 1, GL_FALSE, value.flatten())
                
    def get_uniform_location(self, name):
        """Obtém a localização de um uniform com cache"""
        if name not in self.uniform_cache:
            loc = glGetUniformLocation(self.program, name)
            if loc == -1:
                return None
            self.uniform_cache[name] = loc
        return self.uniform_cache[name]


class Renderer:
    """Renderizador principal com otimizações"""
    
    def __init__(self, width, height):
        self.width = width
        self.height = height
        self.aspect_ratio = width / height
        
        # Configurar OpenGL
        self.setup_opengl()
        
        # Criar shaders
        self.create_shaders()
        
        # Câmera
        self.camera = Camera()
        
        # Buffers de renderização
        self.vaos = {}
        self.vbos = {}
        self.ebos = {}
        
        # Estado de renderização
        self.fog_enabled = True
        self.shadow_enabled = False
        
    def setup_opengl(self):
        """Configurações iniciais do OpenGL"""
        glEnable(GL_DEPTH_TEST)
        glEnable(GL_CULL_FACE)
        glCullFace(GL_BACK)
        
        # Configurar MSAA se disponível
        if config.MSAA_SAMPLES > 0:
            glEnable(GL_MULTISAMPLE)
            
        # Configurar blending para transparência
        glEnable(GL_BLEND)
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)
        
        # Configurar fog
        glEnable(GL_FOG)
        self.update_fog()
        
        # Cor de fundo (será sobrescrita pelo ciclo dia/noite)
        glClearColor(0.5, 0.7, 1.0, 1.0)
        
    def create_shaders(self):
        """Cria todos os shaders necessários"""
        
        # Shader básico para terreno/objetos
        basic_vertex = """
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTexCoord;
        
        out vec3 FragPos;
        out vec3 Normal;
        out vec2 TexCoord;
        out float Visibility;
        
        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        uniform vec3 cameraPos;
        uniform float fogDensity;
        uniform float fogGradient;
        
        void main() {
            vec4 worldPos = model * vec4(aPos, 1.0);
            FragPos = worldPos.xyz;
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoord = aTexCoord;
            
            gl_Position = projection * view * worldPos;
            
            // Fog exponencial
            float distance = length(worldPos.xyz - cameraPos);
            Visibility = exp(-pow((distance * fogDensity), fogGradient));
            Visibility = clamp(Visibility, 0.0, 1.0);
        }
        """
        
        basic_fragment = """
        #version 330 core
        in vec3 FragPos;
        in vec3 Normal;
        in vec2 TexCoord;
        in float Visibility;
        
        out vec4 FragColor;
        
        uniform vec3 color;
        uniform sampler2D texture1;
        uniform bool useTexture;
        uniform vec3 lightDir;
        uniform vec3 lightColor;
        uniform vec3 ambientColor;
        uniform vec3 fogColor;
        
        void main() {
            // Iluminação simples
            vec3 norm = normalize(Normal);
            float diff = max(dot(norm, lightDir), 0.0);
            
            vec3 texColor;
            if (useTexture) {
                texColor = texture(texture1, TexCoord).rgb;
            } else {
                texColor = color;
            }
            
            vec3 lighting = ambientColor + diff * lightColor;
            vec3 result = texColor * lighting;
            
            // Aplicar fog
            FragColor = vec4(mix(fogColor, result, Visibility), 1.0);
        }
        """
        
        # Shader para água
        water_vertex = """
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        layout (location = 2) in vec2 aTexCoord;
        
        out vec3 FragPos;
        out vec3 Normal;
        out vec2 TexCoord;
        out float Visibility;
        
        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;
        uniform vec3 cameraPos;
        uniform float fogDensity;
        uniform float fogGradient;
        uniform float time;
        
        void main() {
            vec3 pos = aPos;
            // Ondulação da água
            pos.y += sin(pos.x * 2.0 + time) * 0.1 + cos(pos.z * 1.5 + time) * 0.1;
            
            vec4 worldPos = model * vec4(pos, 1.0);
            FragPos = worldPos.xyz;
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoord = aTexCoord;
            
            gl_Position = projection * view * worldPos;
            
            float distance = length(worldPos.xyz - cameraPos);
            Visibility = exp(-pow((distance * fogDensity), fogGradient));
            Visibility = clamp(Visibility, 0.0, 1.0);
        }
        """
        
        water_fragment = """
        #version 330 core
        in vec3 FragPos;
        in vec3 Normal;
        in vec2 TexCoord;
        in float Visibility;
        
        out vec4 FragColor;
        
        uniform vec3 waterColor;
        uniform float alpha;
        uniform vec3 lightDir;
        uniform vec3 lightColor;
        uniform vec3 ambientColor;
        uniform vec3 fogColor;
        uniform vec3 cameraPos;
        
        void main() {
            vec3 norm = normalize(Normal);
            vec3 viewDir = normalize(cameraPos - FragPos);
            
            // Reflexo especular simples
            vec3 reflectDir = reflect(-lightDir, norm);
            float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
            
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 lighting = ambientColor + diff * lightColor + spec * 0.3;
            
            vec3 result = waterColor * lighting;
            
            // Aplicar fog e transparência
            vec3 foggedColor = mix(fogColor, result, Visibility);
            FragColor = vec4(foggedColor, alpha);
        }
        """
        
        # Shader para skybox/gradiente do céu
        skybox_vertex = """
        #version 330 core
        layout (location = 0) in vec3 aPos;
        
        out vec3 FragPos;
        
        uniform mat4 projection;
        uniform mat4 view;
        
        void main() {
            vec4 pos = projection * mat4(mat3(view)) * vec4(aPos, 1.0);
            gl_Position = pos.xyww;
            FragPos = aPos;
        }
        """
        
        skybox_fragment = """
        #version 330 core
        in vec3 FragPos;
        
        out vec4 FragColor;
        
        uniform vec3 skyTop;
        uniform vec3 skyBottom;
        uniform float timeOfDay;
        
        void main() {
            float y = normalize(FragPos).y;
            vec3 gradient = mix(skyBottom, skyTop, y * 0.5 + 0.5);
            
            // Ajustar cor baseado na hora do dia
            if (timeOfDay < 0.25) {
                // Amanhecer
                gradient = mix(vec3(0.1, 0.1, 0.2), vec3(1.0, 0.5, 0.2), timeOfDay * 4.0);
            } else if (timeOfDay < 0.5) {
                // Dia
                gradient = mix(vec3(1.0, 0.5, 0.2), vec3(0.3, 0.6, 1.0), (timeOfDay - 0.25) * 4.0);
            } else if (timeOfDay < 0.75) {
                // Entardecer
                gradient = mix(vec3(0.3, 0.6, 1.0), vec3(1.0, 0.3, 0.1), (timeOfDay - 0.5) * 4.0);
            } else {
                // Noite
                gradient = mix(vec3(1.0, 0.3, 0.1), vec3(0.05, 0.05, 0.15), (timeOfDay - 0.75) * 4.0);
            }
            
            FragColor = vec4(gradient, 1.0);
        }
        """
        
        self.basic_shader = ShaderProgram(basic_vertex, basic_fragment)
        self.water_shader = ShaderProgram(water_vertex, water_fragment)
        self.skybox_shader = ShaderProgram(skybox_vertex, skybox_fragment)
        
    def update_fog(self):
        """Atualiza configurações de fog"""
        if self.fog_enabled:
            glFogi(GL_FOG_MODE, GL_EXP2)
            glFogf(GL_FOG_DENSITY, config.FOG_DENSITY)
            glHint(GL_FOG_HINT, GL_NICEST)
        else:
            glDisable(GL_FOG)
            
    def set_fog_color(self, color):
        """Define a cor do fog"""
        glFogfv(GL_FOG_COLOR, color)
        
    def create_vao(self, vertices, normals, tex_coords, indices=None):
        """Cria um VAO com VBOs para geometria"""
        vao = glGenVertexArrays(1)
        glBindVertexArray(vao)
        
        # VBO para posições
        vbo_pos = glGenBuffers(1)
        glBindBuffer(GL_ARRAY_BUFFER, vbo_pos)
        glBufferData(GL_ARRAY_BUFFER, vertices.nbytes, vertices.astype(np.float32), GL_STATIC_DRAW)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, None)
        glEnableVertexAttribArray(0)
        
        # VBO para normais
        vbo_norm = glGenBuffers(1)
        glBindBuffer(GL_ARRAY_BUFFER, vbo_norm)
        glBufferData(GL_ARRAY_BUFFER, normals.nbytes, normals.astype(np.float32), GL_STATIC_DRAW)
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, None)
        glEnableVertexAttribArray(1)
        
        # VBO para coordenadas de textura
        vbo_tex = glGenBuffers(1)
        glBindBuffer(GL_ARRAY_BUFFER, vbo_tex)
        glBufferData(GL_ARRAY_BUFFER, tex_coords.nbytes, tex_coords.astype(np.float32), GL_STATIC_DRAW)
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, None)
        glEnableVertexAttribArray(2)
        
        # EBO para índices (opcional)
        ebo = None
        if indices is not None:
            ebo = glGenBuffers(1)
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo)
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.nbytes, indices.astype(np.uint32), GL_STATIC_DRAW)
            
        glBindVertexArray(0)
        
        return {"vao": vao, "vbo_pos": vbo_pos, "vbo_norm": vbo_norm, "vbo_tex": vbo_tex, 
                "ebo": ebo, "index_count": len(indices) if indices is not None else len(vertices)}
    
    def draw_mesh(self, mesh_data, model_matrix, shader, **uniforms):
        """Desenha uma malha com transformações e uniforms"""
        shader.use()
        
        # Set uniforms comuns
        shader.set_uniform("model", model_matrix)
        for name, value in uniforms.items():
            shader.set_uniform(name, value)
            
        # Bind e draw
        glBindVertexArray(mesh_data["vao"])
        if mesh_data["ebo"] is not None:
            glDrawElements(GL_TRIANGLES, mesh_data["index_count"], GL_UNSIGNED_INT, None)
        else:
            glDrawArrays(GL_TRIANGLES, 0, mesh_data["index_count"])
        glBindVertexArray(0)
        
    def check_frustum_culling(self, position, radius):
        """Verifica se um objeto está dentro do frustum da câmera"""
        # Implementação simplificada baseada em distância
        dist = np.linalg.norm(np.array(position) - np.array(self.camera.position))
        return dist < config.FAR_PLANE
    
    def calculate_lod_level(self, distance):
        """Calcula o nível de LOD baseado na distância"""
        settings = config.get_current_settings()
        lod_bias = settings["lod_bias"]
        
        if distance < 10.0 * lod_bias:
            return 0  # High detail
        elif distance < 25.0 * lod_bias:
            return 1  # Medium detail
        else:
            return 2  # Low detail
            
    def resize(self, width, height):
        """Redimensiona a viewport"""
        self.width = width
        self.height = height
        self.aspect_ratio = width / height if height > 0 else 1.0
        glViewport(0, 0, width, height)
        
    def clear(self):
        """Limpa o buffer de tela"""
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)


def generate_cube():
    """Gera vértices de um cubo unitário"""
    # Vértices
    vertices = np.array([
        # Frente
        -0.5, -0.5,  0.5,   0.5, -0.5,  0.5,   0.5,  0.5,  0.5,
        -0.5, -0.5,  0.5,   0.5,  0.5,  0.5,  -0.5,  0.5,  0.5,
        # Trás
        -0.5, -0.5, -0.5,  -0.5,  0.5, -0.5,   0.5,  0.5, -0.5,
        -0.5, -0.5, -0.5,   0.5,  0.5, -0.5,   0.5, -0.5, -0.5,
        # Esquerda
        -0.5, -0.5, -0.5,  -0.5,  0.5, -0.5,  -0.5,  0.5,  0.5,
        -0.5, -0.5, -0.5,  -0.5,  0.5,  0.5,  -0.5, -0.5,  0.5,
        # Direita
         0.5, -0.5, -0.5,   0.5, -0.5,  0.5,   0.5,  0.5,  0.5,
         0.5, -0.5, -0.5,   0.5,  0.5,  0.5,   0.5,  0.5, -0.5,
        # Cima
        -0.5,  0.5, -0.5,  -0.5,  0.5,  0.5,   0.5,  0.5,  0.5,
        -0.5,  0.5, -0.5,   0.5,  0.5,  0.5,   0.5,  0.5, -0.5,
        # Baixo
        -0.5, -0.5, -0.5,   0.5, -0.5, -0.5,   0.5, -0.5,  0.5,
        -0.5, -0.5, -0.5,   0.5, -0.5,  0.5,  -0.5, -0.5,  0.5,
    ], dtype=np.float32)
    
    # Normais
    normals = np.array([
        # Frente
        0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,
        # Trás
        0, 0,-1,  0, 0,-1,  0, 0,-1,  0, 0,-1,  0, 0,-1,  0, 0,-1,
        # Esquerda
       -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0, -1, 0, 0,
        # Direita
        1, 0, 0,  1, 0, 0,  1, 0, 0,  1, 0, 0,  1, 0, 0,  1, 0, 0,
        # Cima
        0, 1, 0,  0, 1, 0,  0, 1, 0,  0, 1, 0,  0, 1, 0,  0, 1, 0,
        # Baixo
        0,-1, 0,  0,-1, 0,  0,-1, 0,  0,-1, 0,  0,-1, 0,  0,-1, 0,
    ], dtype=np.float32)
    
    # Coordenadas de textura
    tex_coords = np.array([
        0, 0,  1, 0,  1, 1,  0, 0,  1, 1,  0, 1,
        0, 0,  1, 0,  1, 1,  0, 0,  1, 1,  0, 1,
        0, 0,  1, 0,  1, 1,  0, 0,  1, 1,  0, 1,
        0, 0,  1, 0,  1, 1,  0, 0,  1, 1,  0, 1,
        0, 0,  1, 0,  1, 1,  0, 0,  1, 1,  0, 1,
        0, 0,  1, 0,  1, 1,  0, 0,  1, 1,  0, 1,
    ], dtype=np.float32)
    
    return vertices, normals, tex_coords


def generate_sphere(segments=16):
    """Gera vértices de uma esfera (para copas de árvores)"""
    vertices = []
    normals = []
    tex_coords = []
    
    for i in range(segments):
        lat0 = math.pi * (-0.5 + float(i) / segments)
        z0 = math.sin(lat0)
        zr0 = math.cos(lat0)
        
        lat1 = math.pi * (-0.5 + float(i + 1) / segments)
        z1 = math.sin(lat1)
        zr1 = math.cos(lat1)
        
        for j in range(segments):
            lng = 2 * math.pi * float(j) / segments
            x = math.cos(lng)
            y = math.sin(lng)
            
            # Vértices
            vertices.extend([x * zr0, z0, y * zr0])
            vertices.extend([x * zr1, z1, y * zr1])
            vertices.extend([x * zr1, z1, y * zr1])
            
            vertices.extend([x * zr0, z0, y * zr0])
            vertices.extend([x * zr1, z1, y * zr1])
            vertices.extend([x * zr0, z0, y * zr0])
            
            # Normais (mesma direção dos vértices para esfera unitária)
            normals.extend([x * zr0, z0, y * zr0])
            normals.extend([x * zr1, z1, y * zr1])
            normals.extend([x * zr1, z1, y * zr1])
            
            normals.extend([x * zr0, z0, y * zr0])
            normals.extend([x * zr1, z1, y * zr1])
            normals.extend([x * zr0, z0, y * zr0])
            
            # Texturas
            u0, v0 = float(j) / segments, float(i) / segments
            u1, v1 = float(j + 1) / segments, float(i) / segments
            
            tex_coords.extend([u0, v0])
            tex_coords.extend([u1, v1])
            tex_coords.extend([u1, v1])
            
            tex_coords.extend([u0, v0])
            tex_coords.extend([u1, v1])
            tex_coords.extend([u0, v0])
    
    return np.array(vertices, dtype=np.float32), np.array(normals, dtype=np.float32), np.array(tex_coords, dtype=np.float32)


def generate_cylinder(segments=16, height=1.0):
    """Gera vértices de um cilindro (para troncos de árvores)"""
    vertices = []
    normals = []
    tex_coords = []
    
    radius = 0.5
    
    # Lateral
    for i in range(segments):
        angle0 = 2 * math.pi * i / segments
        angle1 = 2 * math.pi * (i + 1) / segments
        
        x0 = math.cos(angle0) * radius
        z0 = math.sin(angle0) * radius
        x1 = math.cos(angle1) * radius
        z1 = math.sin(angle1) * radius
        
        # Vértices
        vertices.extend([x0, -height/2, z0])
        vertices.extend([x1, -height/2, z1])
        vertices.extend([x1, height/2, z1])
        
        vertices.extend([x0, -height/2, z0])
        vertices.extend([x1, height/2, z1])
        vertices.extend([x0, height/2, z0])
        
        # Normais
        nx0, nz0 = math.cos(angle0), math.sin(angle0)
        nx1, nz1 = math.cos(angle1), math.sin(angle1)
        
        normals.extend([nx0, 0, nz0])
        normals.extend([nx1, 0, nz1])
        normals.extend([nx1, 0, nz1])
        
        normals.extend([nx0, 0, nz0])
        normals.extend([nx1, 0, nz1])
        normals.extend([nx0, 0, nz0])
        
        # Texturas
        u0, v0 = float(i) / segments, 0
        u1, v1 = float(i + 1) / segments, 1
        
        tex_coords.extend([u0, v0])
        tex_coords.extend([u1, v0])
        tex_coords.extend([u1, v1])
        
        tex_coords.extend([u0, v0])
        tex_coords.extend([u1, v1])
        tex_coords.extend([u0, v1])
    
    return np.array(vertices, dtype=np.float32), np.array(normals, dtype=np.float32), np.array(tex_coords, dtype=np.float32)


def generate_plane(size=1.0, subdivisions=1):
    """Gera vértices de um plano"""
    vertices = []
    normals = []
    tex_coords = []
    
    step = size / subdivisions
    
    for i in range(subdivisions):
        for j in range(subdivisions):
            x0 = -size/2 + j * step
            x1 = x0 + step
            z0 = -size/2 + i * step
            z1 = z0 + step
            
            # Vértices
            vertices.extend([x0, 0, z0])
            vertices.extend([x1, 0, z0])
            vertices.extend([x1, 0, z1])
            
            vertices.extend([x0, 0, z0])
            vertices.extend([x1, 0, z1])
            vertices.extend([x0, 0, z1])
            
            # Normais (apontando para cima)
            normals.extend([0, 1, 0] * 6)
            
            # Texturas
            u0 = float(j) / subdivisions
            u1 = float(j + 1) / subdivisions
            v0 = float(i) / subdivisions
            v1 = float(i + 1) / subdivisions
            
            tex_coords.extend([u0, v0])
            tex_coords.extend([u1, v0])
            tex_coords.extend([u1, v1])
            
            tex_coords.extend([u0, v0])
            tex_coords.extend([u1, v1])
            tex_coords.extend([u0, v1])
    
    return np.array(vertices, dtype=np.float32), np.array(normals, dtype=np.float32), np.array(tex_coords, dtype=np.float32)
