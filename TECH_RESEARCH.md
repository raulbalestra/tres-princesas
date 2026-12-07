# Pesquisa técnica

Data: 2026-12-06. Objetivo: escolher a base técnica para um jogo 2.5D de qualidade comercial-indie no Wii original,
com o ambiente já validado (Docker `devkitpro/devkitppc`, GCC PowerPC 16.2.0, HBC, Wiiload).

## Método e honestidade sobre a validação
- **Validado localmente (compilado/linkado nesta máquina):** libogc + GRRLIB v4.6.1 (compilado a partir do
  código-fonte dentro da imagem), libpng/zlib/freetype (portlibs), Tremor (`libvorbisidec`) + ASND
  (via o exemplo oficial `oggplayer`), libfat. O jogo completo linka com tudo isso (`scripts/build.sh`).
- **Inspecionado na imagem, não integrado:** SDL2 / SDL2_mixer / SDL2_image, opengx (OpenGL→GX),
  freeglut, box2d, ode, lua5.1, physfs, mxml, jansson, libmodplug, opusfile, libmad, mpg123.
- **Avaliado por conhecimento prévio, não compilado:** Wire3D, Revolution Engine, SuperTux Wii,
  Tiled, Blender→GX. Não houve download/compilação desses projetos nesta etapa; as conclusões abaixo
  sobre eles devem ser lidas como avaliação de risco, não como teste.
- **Ainda não validado no console físico:** nada do jogo (o Wii estava inacessível na rede durante esta sessão).

## Candidatos

| Candidato | Licença | PowerPC / devkitPPC atual | Texturas/modelos | Animação | Maturidade | Integração | Evidência no Wii | Decisão |
|---|---|---|---|---|---|---|---|---|
| **libogc** (devkitPro) | zlib/BSD-like | nativo, é a base | GX direto (TPL, formatos GX) | — | alta, ativa | — | todo homebrew | **base** |
| **GRRLIB 4.6.1** | MIT | compila limpo na imagem atual | PNG/JPG/BMP→RGBA8 tiled, 2D/3D simples em GX | não (fazemos a nossa) | alta, release ago/2025 | baixa | muitos homebrews; compilado aqui | **usado** (init/vídeo/PNG); desenho próprio em GX |
| SDL2 (port Wii) | zlib | presente na imagem | SDL_Renderer sobre GX/opengx | não | média | média | ports como SuperTux | não: camada extra, overhead e menos controle de batch/blend |
| opengx | MIT/BSD | presente | OpenGL 1.x sobre GX | não | média | média-alta | ports GL | reservado para 3D futuro, se necessário |
| Wire3D | LGPL | engine C++ antiga (2010–12) | modelos próprios | sim (simples) | baixa, parada | alta (toolchain antiga) | demos | não: risco de compilar com GCC 16 e licença LGPL com link estático |
| Revolution Engine | GPL/LGPL (antiga) | antiga | modelos | parcial | muito baixa | alta | demos | não |
| SuperTux Wii | GPL | port SDL | tilemaps 2D | sprites | média | n/a (é um jogo) | roda no Wii | referência de viabilidade de plataforma 2D; código GPL não reutilizado |
| Tremor + ASND (`oggplayer`) | BSD-3 / libogc | presente/compila | — | — | alta | baixa | exemplo oficial | **usado** para música em streaming |
| libmodplug/MODPlay | domínio público / libogc | presente | — | — | alta | baixa | muitos homebrews | alternativa para música compacta (não usada) |
| box2d / ode | MIT / BSD-LGPL | presentes | — | — | alta | média | — | não: física de plataforma precisa de controle fino, feita à mão |
| Tiled (editor) | GPL (editor), dados livres | ferramenta de PC | TMX/TMJ | — | alta | baixa | — | planejado como editor futuro; conversor atual usa ASCII (ver ASSET_PIPELINE) |
| Blender 5 (local) | GPL (ferramenta) | ferramenta de PC | render/baking | sim | alta | média | — | disponível; planejado para pré-render de cenários/props em mundos futuros |
| rembg / U²-Net / IS-Net | MIT (código) / Apache-2.0 (modelos) | ferramenta de PC | recorte | — | alta | baixa | — | **usado** offline no pipeline das personagens |

## Bibliotecas de assets avaliadas
- **Kenney.nl (CC0)** e **OpenGameArt** (licenças variadas): cobrem tiles/inimigos, mas o estilo
  "flat"/pixel destoaria das personagens renderizadas (pinturas semirealistas). A direção de arte pede
  não misturar estilos indiscriminadamente → **toda a arte desta fase é gerada proceduralmente** com
  uma paleta única (ver `ART_DIRECTION.md`). Kenney continua sendo opção para UI/ícones e SFX CC0.
- **Fontes**: Cinzel Decorative e Fredoka (SIL OFL 1.1, Google Fonts) — baixadas e convertidas para
  atlas bitmap.

## Decisões de arquitetura derivadas
1. **libogc + GRRLIB para infraestrutura, renderer próprio em GX**: GRRLIB faz vídeo/FIFO/xfb e PNG→textura;
   o desenho do jogo usa um batch próprio (um `GX_Begin` por troca de textura/blend), com skew/rotação/pivô,
   aditivo e 9-slice. Isso dá controle de draw calls que o `GRRLIB_DrawPart` (1 draw por sprite) não dá.
2. **Personagens como "cut-out rig" 2D a partir das fichas** em vez de modelo 3D: preserva rosto, cabelo e
   roupas reais das fichas (exigência), cabe no orçamento do Wii e permite animação procedural rica
   (respiração, passada, squash/stretch, inclinação, rastros). Modelos 3D fiéis exigiriam modelagem
   manual — registrado no ROADMAP como evolução possível (Blender + retargeting).
3. **Assets embutidos no DOL** (4,6 MB): elimina dependência de SD/FTP para a vertical slice. O DOL
   cabe com folga na MEM1 (24 MB); texturas decodificadas ~8 MB.
4. **Música em Ogg Vorbis streaming (Tremor) + SFX PCM 16-bit BE em ASND**.
5. **Fases baseadas em dados** (ASCII seccionado → header C com autotile), sem plataformas no código.

## Limitações conhecidas
- O encoder Vorbis do ffmpeg local é o nativo (experimental); qualidade aceitável a 112 kbps. Se houver
  artefatos audíveis na TV, trocar por `libvorbis` (instalar ffmpeg com libvorbis) ou usar MOD.
- GCC 16 sob emulação amd64 no Colima teve um ICE com `-j` alto; build fixada em `JOBS=4`.
