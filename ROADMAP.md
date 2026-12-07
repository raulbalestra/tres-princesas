# Roadmap

## Marco 0 — Base técnica ✅ (2026-12-06)
Imagem Docker reproduzível (devkitppc + GRRLIB 4.6.1), Wiiload HAXX 0.5/zlib próprio, scripts
setup/build/deploy/build-and-run/package/debug/ftp, log UDP, overlay de desempenho.

## Marco 1 — Vertical slice "Floresta Encantada" (rodando no console; ajustes de dificuldade em andamento)
- [x] Pipeline de personagens (recorte local → atlas + pivôs) e rig procedural
- [x] Arte procedural do mundo 1, UI, logo, fontes
- [x] Trilha (4) e SFX (23) originais
- [x] Fase de dados com autotile + validação + prévia
- [x] Movimento, poderes, inimigos, plataformas, coletáveis, segredos, checkpoint
- [x] Minichefe em 3 etapas, portal, resultados, save
- [x] Coop local básico, modo assistido
- [x] Simulação headless com sanitizers
- [x] Enviar ao Wii e rodar no console (confirmado no console)
- [ ] Ajustes de feel/dificuldade (balanceamento do chefe, lago)
- [ ] Medir FPS/memória reais e otimizar se < 60 FPS

## Marco 1b — Fases do Mundo 1
- [x] 1-2 **O Lago das Bolhas** (nado, peixes, águas-vivas, correntes de bolhas, música própria) — compilado, falta testar no console
- [x] 1-3 Copa das Árvores Gigantes, 1-4 Pântano das Lanternas + chefe

## Marco 2 — Polimento da slice
- Mais quadros intermediários nas personagens (recortar mais poses das fichas; interpolação por partes
  — tronco/pernas — para passada real), expressões faciais em eventos (vitória/dano) a partir dos close-ups.
- Transições de cena com íris/estrelas; cartão de título da fase animado.
- Opções: volume, vibração, tamanho do texto; tela de controles.
- Validação automática de texturas no build; importador Tiled (`.tmj`).
- Menu de pausa com mapa da fase e contagem de selos.

## Marco 3 — Mundo 2 (Cavernas de Cristal)
Nova paleta/arte, iluminação por luz (sprites aditivos + escuridão por multiplicação), cristais que refletem
estrelas, vagonete (protótipo do modo corrida), Golem de Ametista.

## Marco 4 — Corridas em veículos mágicos
Modo auto-runner 2.5D com faixas, câmera dinâmica e pista de dados.

## Marco 5 — Mundos 3–5, chefe final, cooperação obrigatória
## Avaliações futuras
- Personagens em 3D low-poly a partir das fichas (Blender, retargeting de animações) se o rig 2D limitar.
- Cenários pré-renderizados no Blender (baking de luz) para mundos 2+.
- Texturas comprimidas (CMPR/I4/IA4) para fundos grandes se a memória apertar.
