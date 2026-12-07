# Três Princesas — O Reino Perdido

[English](README.md) · **Português**


Jogo de plataforma 2.5D original, feito em C, que roda no **Nintendo Wii** (homebrew), no **Mac**, no
**Android** e no **Linux**. Três princesas recuperam os Fragmentos da Coroa: Lara (velocidade),
Estela (estrelas) e Flora (natureza). Tem cooperativo para 2 jogadores, fase aquática, chefe e modo assistido
para crianças pequenas.

Toda a arte, a música e os efeitos são **gerados por scripts Python** do próprio projeto. Nenhum asset
proprietário.

**A ideia é cada família fazer o seu.** Troque as princesas pelos seus filhos (foto ou desenho), mude os
nomes, as cores, as fases e os poderes. O jeito mais fácil é abrir a pasta no **Claude Code** e pedir. Veja os
prompts prontos em [CUSTOMIZAR.md](CUSTOMIZAR.md).

## Jogar rápido

| Plataforma | O que precisa | Comando |
|---|---|---|
| Mac | `brew install sdl2 cmake` | `scripts/build-mac.sh` |
| Mac (app para compartilhar) | Xcode Command Line Tools, cmake | `scripts/package-mac.sh` → `dist/mac/Tres-Princesas-Mac.zip` |
| Android | Android Studio (SDK, NDK 27.1, CMake 3.22.1), JDK 17 | `scripts/build-android.sh` → APK em `platform/android/app/build/outputs/apk/debug/` |
| Linux | `libsdl2-dev`, cmake, gcc (compila no Ubuntu 24.04; ainda não jogado) | `cmake -S platform/sdl -B build/sdl && cmake --build build/sdl` |
| Wii | Docker; Wii com Homebrew Channel | `scripts/setup.sh` (uma vez) e `scripts/build.sh` → `game/tres-princesas.dol` |

Idioma: English ou Português, escolhido na tela de título (setas esquerda/direita).

Downloads prontos para jogar (app de Mac e APK) ficam na página de [Releases](../../releases).

Controles no computador: setas/WASD andam, Espaço pula, X ataca, C usa o poder, Enter pausa. Controles de
videogame (Xbox/PlayStation/Switch) funcionam; o 2º controle é a jogadora 2. No Android há botões na tela.

Para regerar arte, música e personagens: `scripts/setup.sh` (cria `tools/.venv`) e depois `scripts/assets.sh`.

## Documentação
- [CUSTOMIZAR.md](CUSTOMIZAR.md): como personalizar (com prompts para o Claude).
- [GAME_DESIGN.md](GAME_DESIGN.md), [ROTEIRO.md](ROTEIRO.md): o jogo.
- [ARCHITECTURE.md](ARCHITECTURE.md), [ASSET_PIPELINE.md](ASSET_PIPELINE.md): o código e os assets.
- [TESTING.md](TESTING.md): testes automáticos e checklists.
- [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md): bibliotecas e fontes usadas.

## Licença
Código e assets gerados: MIT (ver [LICENSE](LICENSE)). Bibliotecas de terceiros mantêm as próprias licenças.
