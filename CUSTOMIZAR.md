# Customizar o jogo

[English](CUSTOMIZE.md) · **Português**

O projeto foi feito para cada um adaptar para a própria família. O caminho mais fácil:

1. Instale o [Claude Code](https://claude.com/claude-code) e abra esta pasta no terminal: `claude`.
2. O Claude lê o [CLAUDE.md](CLAUDE.md) e já sabe como o projeto funciona.
3. Copie um dos prompts abaixo, troque o que está entre `<>` e mande.

Você também pode fazer tudo à mão: cada seção diz quais arquivos mudar.

## Prompts prontos

### Colocar meus filhos como personagens
> Quero trocar as três princesas pelos meus filhos. As fichas estão em `assets/characters/private/`:
> `<ana.png>`, `<pedro.png>`, `<julia.png>` (desenhos/fotos com as poses de lado, correndo, pulando,
> atacando e de frente). Os nomes são `<Ana>`, `<Pedro>` e `<Júlia>`. Ajuste o `poses.json`, rode o
> pipeline de personagens, troque os nomes e títulos no jogo e compile para o Mac para eu testar.
> As imagens são pessoais: processe tudo localmente e não coloque essas fotos no repositório.

Dica: a ficha ideal é uma imagem por criança com 5 a 7 poses de corpo inteiro, todas olhando para a
**direita** (exceto a frontal), separadas umas das outras, num fundo liso. Pode ser desenho feito à mão,
desenho gerado por você em outro app, ou foto recortada. Veja o exemplo em `assets/characters/lara.png`.

### Só mudar nomes e cores
> Renomeie as princesas para `<nomes>` e mude a cor do vestido da segunda para `<verde>`. Atualize os
> textos do jogo, o `poses.json` e os documentos.

### Ter mais (ou menos) personagens
> Quero `<2 / 4>` personagens jogáveis em vez de 3. A quarta é `<nome>`, com o poder de `<descrição>`.

### Criar uma fase nova
> Crie uma fase nova como `<1-5>` com tema `<neve / castelo / deserto>`, no estilo das fases existentes,
> com `<dificuldade fácil para uma criança de 5 anos>`. Rode os testes de alcance e a simulação.

### Mudar a dificuldade
> O jogo está difícil para `<minha filha de 4 anos>`. Deixe mais fácil: `<menos inimigos, mais vida,
> pulos mais altos>`.

### Mudar a música
> Faça uma música nova para a fase `<do lago>`, mais `<alegre e rápida>`, usando o sintetizador do
> `tools/build_audio.py`.

### Gerar para outra plataforma
> Gere o APK do Android / o app de Mac para eu mandar para `<os avós>`.

## Onde fica cada coisa (para quem quer mexer à mão)

| O quê | Onde |
|---|---|
| Fichas das personagens | `assets/characters/<nome>.png` + caixas das poses em `assets/characters/poses.json` |
| Ordem e nomes internos das personagens | `CHAR_ORDER` em `tools/build_characters.py`, `CHAR_*` em `game/source/core/assets.h` |
| Nome, título, velocidade, pulo e vida | tabela no topo de `game/source/game/player.c` |
| Ataques e poderes | `player.c` (funções de ataque e poder, um `case` por personagem) |
| Fases | `assets/levels/*.txt` (legenda no topo de cada arquivo) |
| Arte do mundo, inimigos e itens | `tools/build_art.py` (tudo desenhado por código) |
| Músicas e efeitos sonoros | `tools/build_audio.py` |
| Textos dos menus | `game/source/scenes/menus.c` |
| Princesas padrão (o exemplo) | `tools/make_placeholder_sheets.py` |

Depois de mudar arte/música/personagens: `scripts/assets.sh` (precisa do `scripts/setup.sh` uma vez).
Depois de mudar fases: qualquer build reconverte sozinho.

## Privacidade das fotos das crianças
- Guarde fichas e fotos pessoais em `assets/characters/private/`: essa pasta está no `.gitignore`.
- As imagens geradas a partir delas (`game/data/char_*.png`, `front_*.png`, `portrait_*.png`) **contêm as
  crianças**. Se o seu repositório for público, não faça commit delas: use um repositório privado ou um
  branch local.
- O APK e o app de Mac também levam as imagens. Mande só para quem você quiser.
- O recorte de fundo (rembg) roda no seu computador; nada é enviado para a internet.
