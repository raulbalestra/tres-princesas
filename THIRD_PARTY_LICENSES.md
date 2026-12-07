# Licenças de terceiros

## Linkado no jogo (boot.dol)
| Componente | Versão | Licença | Uso |
|---|---|---|---|
| libogc (devkitPro) | imagem `devkitpro/devkitppc:latest` | zlib-style (ver `/opt/devkitpro/licenses`) | SO/hardware, GX, ASND, WPAD, libfat |
| GRRLIB | 4.6.1 (`vendor/GRRLIB`, tag v4.6.1) | MIT — `vendor/GRRLIB/LICENCE.md` | vídeo, PNG→textura |
| pngu (no GRRLIB) | 4.6.1 | MIT-compatível (parte do GRRLIB) | decodificação PNG |
| libpng, zlib, libjpeg-turbo, freetype, bzip2, brotli | portlibs devkitPro | libpng / zlib / IJG+BSD / FTL / bzip2 / MIT | dependências do GRRLIB |
| Tremor (libvorbisidec), libogg | portlibs devkitPro | BSD-3 (Xiph.Org) | música Ogg |
| oggplayer.c/.h | wii-examples (Hermes 2008, Tantric 2009) | BSD-3 (aviso preservado no arquivo) | streaming de música |

## Porte Mac/Android (platform/sdl, platform/android)
| Biblioteca | Licença | Pasta |
|---|---|---|
| SDL 2.32.10 (incl. projeto android-project) | zlib | `vendor/SDL2-2.32.10` |
| stb_image 2.34, stb_vorbis 1.25 (Sean Barrett) | domínio público / MIT | `vendor/stb` |

## Ferramentas (não distribuídas)
devkitPPC/GCC (GPL, ferramenta), Docker/Colima, Python, Pillow (MIT-CMU), NumPy/SciPy (BSD),
rembg (MIT) + modelo IS-Net (Apache-2.0), ffmpeg (LGPL/GPL, ferramenta), Blender (GPL, ferramenta).

## Fontes (convertidas em atlas e embutidas)
| Fonte | Licença | Arquivo |
|---|---|---|
| Cinzel Decorative (Natanael Gama) | SIL OFL 1.1 | `assets/fonts/OFL-CinzelDecorative.txt` |
| Fredoka (Milena Brandão) | SIL OFL 1.1 | `assets/fonts/OFL-Fredoka.txt` |

## Arte, música e efeitos
Toda arte do mundo, UI, inimigos, chefe, logo, música e efeitos foram **gerados pelos scripts deste
projeto** (`tools/`), sem samples ou imagens de terceiros.
As personagens derivam das fichas em `assets/characters/` (`assets/characters/`), uso privado.
Nenhum asset proprietário (Nintendo ou outros) é usado.
