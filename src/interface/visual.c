/* Efeitos visuais da cena 3D. Ver visual.h.
 *
 * Tudo aqui e feito com dois shaders pequenos (programas que rodam na placa
 * de video). Eles estao escritos em GLSL dentro de strings; o resto e C. */
#include <stddef.h>
#include "raylib.h"
#include "rlgl.h"
#include "visual.h"

/* O PC usa GLSL 330 e o navegador (WebGL) usa GLSL 100. Os dois shaders sao
 * escritos uma vez so; o cabecalho ajusta as diferencas. */
#ifdef PLATFORM_WEB
#define CABECALHO "#version 100\nprecision mediump float;\n#define SAIDA gl_FragColor\n"
#define CABECALHO_DERIV "#version 100\n#extension GL_OES_standard_derivatives : enable\nprecision mediump float;\n#define SAIDA gl_FragColor\n"
#else
#define CABECALHO "#version 330\n#define varying in\n#define texture2D texture\nout vec4 finalColor;\n#define SAIDA finalColor\n"
#define CABECALHO_DERIV CABECALHO
#endif

/* Pos-processamento da cena: miniatura + brilho + cores + cantos. */
static const char *FS_CENA = CABECALHO
"varying vec2 fragTexCoord;\n"
"varying vec4 fragColor;\n"
"uniform sampler2D texture0;\n"
"uniform vec2 resolucao;\n"
"uniform float foco;\n"
"uniform float forca;\n"
"void main(){\n"
"    vec2 uv = fragTexCoord;\n"
"    vec2 px = 1.0 / resolucao;\n"
     /* miniatura: quanto mais longe da faixa de foco, mais desfoque */
"    float sy = 1.0 - uv.y;\n"
"    float desf = smoothstep(0.10, 0.48, abs(sy - foco)) * forca;\n"
"    vec3 soma = texture2D(texture0, uv).rgb;\n"
"    vec3 brilho = vec3(0.0);\n"
"    for(int i = 0; i < 12; i++){\n"
"        float a = float(i) * 2.39996;\n"              /* espiral de ouro: amostras bem espalhadas */
"        float r = sqrt((float(i) + 0.5) / 12.0);\n"
"        vec2 d = vec2(cos(a), sin(a)) * r;\n"
"        soma += texture2D(texture0, uv + d * px * desf * 9.0).rgb;\n"
"        vec3 b = texture2D(texture0, uv + d * px * 16.0).rgb;\n"
"        brilho += max(b - vec3(0.84), vec3(0.0));\n"    /* so o que e bem claro brilha */
"    }\n"
"    vec3 cor = soma / 13.0 + brilho / 12.0 * 1.2;\n"
     /* cores de cinema: mais saturacao, um pouco de contraste e tom quente */
"    float l = dot(cor, vec3(0.299, 0.587, 0.114));\n"
"    cor = mix(vec3(l), cor, 1.16);\n"
"    cor = (cor - 0.5) * 1.07 + 0.5;\n"
"    cor *= vec3(1.04, 1.0, 0.95);\n"
     /* cantos levemente mais escuros */
"    vec2 v = uv - 0.5;\n"
"    cor *= 1.0 - dot(v, v) * 0.6;\n"
"    SAIDA = vec4(clamp(cor, 0.0, 1.0), 1.0);\n"
"}\n";

/* Luz nos bonecos. Duas tecnicas adaptadas do Eruption Engine (Apache-2.0):
 *  - leitura "bilinear nitida" (shaders/common/sprite_sample.glsl): o pixel art
 *    ampliado fica nitido, mas a borda entre os pixels sai suave, sem serrilhado;
 *  - luz hemisferica ceu/chao + sol + luz minima de 0,3
 *    (shaders/lighting/forward_sprite.frag).
 * O relevo (normal) vem da borda do desenho e das diferencas de brilho. */
static const char *FS_BONECO = CABECALHO_DERIV
"varying vec2 fragTexCoord;\n"
"varying vec4 fragColor;\n"
"uniform sampler2D texture0;\n"
"uniform vec4 colDiffuse;\n"
"uniform vec2 texel;\n"
"uniform vec2 luz;\n"
"float lum(vec4 c){ return dot(c.rgb, vec3(0.3, 0.59, 0.11)) * c.a; }\n"
"vec4 amostra(vec2 uv, vec2 fw){\n"
"    vec2 tam = 1.0 / texel;\n"
"    if(max(fw.x, fw.y) > 1.0) return texture2D(texture0, uv);\n"
"    vec2 p = uv * tam - 0.5;\n"
"    vec2 i0 = floor(p);\n"
"    vec2 f = p - i0;\n"
"    vec2 w = clamp((f - 0.5) / max(fw, vec2(0.0001)) + 0.5, 0.0, 1.0);\n"
"    vec2 lo = (i0 + 0.5) / tam, hi = (i0 + 1.5) / tam;\n"
"    vec4 c00 = texture2D(texture0, vec2(lo.x, lo.y)), c10 = texture2D(texture0, vec2(hi.x, lo.y));\n"
"    vec4 c01 = texture2D(texture0, vec2(lo.x, hi.y)), c11 = texture2D(texture0, vec2(hi.x, hi.y));\n"
"    vec4 w4 = vec4((1.0 - w.x) * (1.0 - w.y), w.x * (1.0 - w.y), (1.0 - w.x) * w.y, w.x * w.y);\n"
"    float a = dot(w4, vec4(c00.a, c10.a, c01.a, c11.a));\n"
"    vec3 rgb = c00.rgb * c00.a * w4.x + c10.rgb * c10.a * w4.y + c01.rgb * c01.a * w4.z + c11.rgb * c11.a * w4.w;\n"
"    return vec4(rgb / max(a, 0.0001), a);\n"
"}\n"
"void main(){\n"
"    vec2 uv = fragTexCoord;\n"
"    vec2 fw = fwidth(uv) / texel;\n"
"    vec4 c = amostra(uv, fw) * colDiffuse * fragColor;\n"
"    if(c.a < 0.35){\n"
     /* contorno marrom-escuro feito aqui (antes eram 4 copias desenhadas no processador) */
"        float m = 0.0;\n"
"        vec2 o = texel * 2.0;\n"
"        m = max(m, texture2D(texture0, uv + vec2(o.x, 0.0)).a);\n"
"        m = max(m, texture2D(texture0, uv - vec2(o.x, 0.0)).a);\n"
"        m = max(m, texture2D(texture0, uv + vec2(0.0, o.y)).a);\n"
"        m = max(m, texture2D(texture0, uv - vec2(0.0, o.y)).a);\n"
"        if(m < 0.5) discard;\n"
"        SAIDA = vec4(vec3(0.20, 0.13, 0.12) * colDiffuse.rgb, 1.0);\n"
"        return;\n"
"    }\n"
"    vec2 dx = vec2(texel.x * 3.0, 0.0), dy = vec2(0.0, texel.y * 3.0);\n"
"    vec4 e = texture2D(texture0, uv - dx), d = texture2D(texture0, uv + dx);\n"
"    vec4 b = texture2D(texture0, uv - dy), t = texture2D(texture0, uv + dy);\n"
"    vec2 g = vec2(d.a - e.a, t.a - b.a) + vec2(lum(d) - lum(e), lum(t) - lum(b)) * 0.25;\n"
"    vec3 n = normalize(vec3(-g * 1.4, 1.0));\n"
"    vec3 L = normalize(vec3(luz, 0.9));\n"
"    float dif = max(dot(n, L), 0.0);\n"
"    vec3 hemi = mix(vec3(0.36, 0.30, 0.26), vec3(0.52, 0.56, 0.64), 0.5 + 0.5 * n.y);\n"
"    vec3 luzf = hemi + vec3(1.0, 0.95, 0.85) * dif * 0.42 + 0.3;\n"
"    float borda = clamp(1.0 - n.z, 0.0, 1.0) * clamp(dot(normalize(n.xy + 0.0001), luz), 0.0, 1.0);\n"
"    vec3 cor = c.rgb * luzf + vec3(1.0, 0.94, 0.80) * borda * 0.12;\n"
"    SAIDA = vec4(min(cor, vec3(1.0)), c.a);\n"
"}\n";

static Shader sh_cena, sh_boneco;
static int u_res, u_foco, u_forca, u_texel, u_luz;
static RenderTexture2D cena;
static int larg, alt;
static bool pronto, ligado = true, desenhando_cena;

void visual_iniciar(int largura, int altura){
    larg = largura; alt = altura;
    sh_cena = LoadShaderFromMemory(NULL, FS_CENA);
    sh_boneco = LoadShaderFromMemory(NULL, FS_BONECO);
    /* se a placa de video nao aceitar os shaders, o jogo segue sem efeitos */
    if(!IsShaderValid(sh_cena) || !IsShaderValid(sh_boneco)) return;
    u_res = GetShaderLocation(sh_cena, "resolucao");
    u_foco = GetShaderLocation(sh_cena, "foco");
    u_forca = GetShaderLocation(sh_cena, "forca");
    u_texel = GetShaderLocation(sh_boneco, "texel");
    u_luz = GetShaderLocation(sh_boneco, "luz");
    float res[2] = {(float)largura, (float)altura};
    SetShaderValue(sh_cena, u_res, res, SHADER_UNIFORM_VEC2);
    float tx[2] = {1.0f / 2048, 1.0f / 2048};   /* folha de sprites (atlas) */   /* tamanho da textura de cada boneco */
    SetShaderValue(sh_boneco, u_texel, tx, SHADER_UNIFORM_VEC2);
    float lz[2] = {-0.62f, 0.78f};            /* o sol vem de cima e da esquerda */
    SetShaderValue(sh_boneco, u_luz, lz, SHADER_UNIFORM_VEC2);
    cena = LoadRenderTexture(largura, altura);
    SetTextureFilter(cena.texture, TEXTURE_FILTER_BILINEAR);
    pronto = true;
}

void visual_finalizar(void){
    if(!pronto) return;
    UnloadShader(sh_cena);
    UnloadShader(sh_boneco);
    UnloadRenderTexture(cena);
    pronto = false;
}

void visual_ativar(bool l){ ligado = l; }
bool visual_ativo(void){ return pronto && ligado; }

void visual_cena_comecar(Color fundo){
    desenhando_cena = visual_ativo();
    if(desenhando_cena){
        EndTextureMode();          /* sai da tela de interface... */
        BeginTextureMode(cena);    /* ...e desenha a cena na textura propria */
    }
    ClearBackground(fundo);
}

void visual_cena_terminar(RenderTexture2D tela, float foco, float forca){
    if(!desenhando_cena) return;
    desenhando_cena = false;
    EndTextureMode();
    BeginTextureMode(tela);
    SetShaderValue(sh_cena, u_foco, &foco, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh_cena, u_forca, &forca, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(sh_cena);
    DrawTextureRec(cena.texture, (Rectangle){0, 0, (float)larg, (float)-alt}, (Vector2){0, 0}, WHITE);
    EndShaderMode();
}

void visual_luz_comecar(void){ if(visual_ativo()) BeginShaderMode(sh_boneco); }
void visual_luz_terminar(void){ if(visual_ativo()) EndShaderMode(); }

Vector3 visual_direcao_sombra(void){ return (Vector3){0.62f, 0, 0.42f}; }
