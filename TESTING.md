# Testes

## Estados (não pular etapas)
**Implementado** → **Compilado** → **Enviado ao Wii** → **Validado no console** (só com confirmação humana
vendo a TV / usando o controle).

## Status da vertical slice (2026-12-06)
Feedback do 1º teste no console: "funcionou", mas faltava abaixar e a fase estava muito difícil → ajustado.

| Funcionalidade | Impl. | Compilado | Enviado | Validado |
|---|---|---|---|---|
| Boot, carregamento de assets embutidos | ✅ | ✅ | ✅ | ✅ |
| Tela inicial (logo, princesas, parallax, música) | ✅ | ✅ | ✅ | ✅ ("funcionou") |
| Seleção das 3 princesas + modo assistido | ✅ | ✅ | ✅ | ✅ ("funcionou") |
| Fase Floresta (8 seções, parallax 7 camadas) | ✅ | ✅ | ✅ | ✅ ("funcionou") |
| Movimento (acel., coyote, buffer, pulo variável, quina) | ✅ | ✅ | ✅ | ✅ ("funcionou") |
| Poderes individuais | ✅ | ✅ | ❌ | ❌ |
| Abaixar (baixo) | ✅ | ✅ | ⏳ | ❌ |
| Dificuldade infantil (½ coração por golpe, lago com 3 plataformas sincronizadas) | ✅ | ✅ | ⏳ | ❌ |
| Inimigos (besouro, morcego, planta) | ✅ | ✅ | ❌ | ❌ |
| Plataformas móveis H/V, mão única, ponte | ✅ | ✅ | ❌ | ❌ |
| Coletáveis, selos, segredo, corações | ✅ | ✅ | ❌ | ❌ |
| Checkpoint, morte, recuperação de buraco/água | ✅ | ✅ | ❌ | ❌ |
| Minichefe (3 etapas) + portal + resultados | ✅ | ✅ | ❌ | ❌ |
| Música (4 faixas) e 23 SFX | ✅ | ✅ | ❌ | ❌ |
| Partículas, hitstop, shake, rumble | ✅ | ✅ | ❌ | ❌ |
| Coop local (J2 entra) | ✅ | ✅ | ❌ | ❌ |
| Save no SD | ✅ | ✅ | ❌ | ❌ |
| Overlay de debug, log UDP | ✅ | ✅ | ❌ | ❌ |
| Fase 1-2 "O Lago das Bolhas" (nado, peixe, água-viva, corrente, música própria) | ✅ | ⏳ | ❌ | ❌ |
| Pacote HBC (boot.dol, icon.png, meta.xml) — instalado no SD via zip pelo Wiiload | ✅ | ✅ | ✅ | ✅ (instalou e aparece no HBC) |

## Testes automáticos (host)
`tests/run_sim.sh` — compila a lógica (player, entidades, chefe, nível, mundo, partículas) no Mac com
**AddressSanitizer + UBSan** e roda um bot com as 3 princesas (normal/assistido/invencível) e cenários
começando na arena. Resultado desta sessão: **sem crashes, sem acesso inválido, sem NaN**; chefe derrotado
e fase concluída com as 3 princesas a partir da arena.
Achados que viraram correções: vão inicial de 4 tiles impossível para Estela/Flora paradas → 3 tiles;
plataformas do lago acima do alcance do pulo (124 px > ~110 px) → rebaixadas.
Limitação: o bot não é bom em plataformas móveis — passar da metade da fase depende de teste humano.

## Checklist da fase do lago (1-2)
1. A água parece água (azul mais escuro no fundo, superfície ondulando na frente da princesa)?
2. Nadar é gostoso? Apertar o pulo várias vezes para subir é fácil para as crianças? Afunda rápido/devagar demais?
3. Sair da água para a ilha e para a margem final funciona com um toque no pulo?
4. Peixes e águas-vivas dão para ver bem e desviar? Muito difícil?
5. Corrente de bolhas leva para cima? Cogumelo do 1º selo (segure o pulo) alcança o bloco?
6. Gruta: dá para entender que precisa mergulhar (baixo) por baixo do teto?
7. Música do lago em loop sem emenda? FPS na fase (muitas bolhas/água)?
8. Save antigo: quem já tinha zerado 1-1 continua com 1-2 (lago) liberada; o progresso da Copa/Pântano vai para 1-3/1-4.

## Versão Mac / Android (SDL)
Para testar sem o Wii. **Não conta como "validado no console"** — o alvo continua sendo o Wii.
- Mac: `scripts/build-mac.sh`. Setas/WASD andam, Espaço/Z pula, X ataca, C poder, Enter pausa, Tab depuração.
  Controle USB/Bluetooth funciona; o 2º controle é a jogadora 2.
- Compartilhar com outro Mac: `scripts/package-mac.sh` → `dist/mac/Tres-Princesas-Mac.zip` (SDL2 estático, arm64+x86_64,
  macOS 11+, assinatura ad-hoc: na 1ª vez abrir com botão direito → Abrir).
- Android: `scripts/build-android.sh` (com o emulador aberto). Botões na tela: direcional à esquerda,
  Pular/Atacar/Poder à direita, "II" pausa. O voltar do Android também pausa.
- Ganchos de teste (variáveis de ambiente, Mac): `TP_LEVEL=fase,princesa` entra direto na fase,
  `TP_SHOTS=quadros` salva `build/shot_N.bmp` e sai, `TP_TOUCH=1` mostra os botões de toque, `TP_LANG=0|1` força português/inglês,
  `TP_HIDE_CHARS=1` esconde as personagens (para capturas sem as fotos das crianças).
- Save: `SDL_GetPrefPath` (Mac: `~/Library/Application Support/...`; Android: dados do app).

## Checklist no console (pedir a quem joga)
1. Boot: tela "Carregando o Reino..." e depois o título com música? Quanto tempo leva?
2. Overlay (`−`): FPS na fase (meta 60), CPU ms, memória livre. Anotar os piores valores (arena do chefe).
3. Imagem: cores, nitidez dos tiles, costuras entre tiles, personagens bem recortadas? 4:3 ou 16:9?
4. Controle: pulo responde na hora? Altura variável perceptível? Correr/virar é gostoso?
5. Cada princesa: poder funciona? Levitar e salto duplo (Estela), arrancada (Lara), bolha (Flora).
6. Lago com plataformas móveis: dá para passar? Muito difícil para crianças?
7. Segredos: parede falsa nas ruínas, selo no alto dos espinhos, selo embaixo da ponte.
8. Chefe: ataques são legíveis? Muito fácil/difícil (Lara pareceu fácil na simulação)?
9. Som: música em loop sem emenda? Volume dos SFX? Chiado/artefato no Ogg?
10. Coop: segundo Wiimote entra com 2?
11. Fim: tela de resultados; "Novo recorde salvo" aparece com SD inserido?
12. HOME volta ao Homebrew Channel.

## Log pela rede
`scripts/debug.sh` compila com `DEBUG=1`, envia e escuta UDP 5577; o log também vai para `build/netlog.txt`.
O jogo envia boot, tempo de decodificação de assets, FPS/CPU a cada segundo (com overlay ligado), eventos de save.
