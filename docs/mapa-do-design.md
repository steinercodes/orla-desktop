# Mapa do design

O protótipo v2 permanece integral e é a referência visual congelada. Os componentes nativos são regidos pelo escopo em `dados/native-profile.json`; capturas de navegador/terminal não são metas de implementação.

## Como ler um arquivo `.dc.html`

A parte dentro de `<x-dc>` é a marcação. `{{nome}}` é um valor devolvido por `renderVals()`, no script do mesmo arquivo; `<sc-for>` repete, `<sc-if>` mostra ou esconde, `<dc-import name="X">` inclui `X.dc.html`. Medidas específicas ficam no `style` do elemento; as comuns, nas classes de `orla-kit.css`.

## Shell

| Componente | Marcação | Classes | Referência |
|---|---|---|---|
| Barra e ilhas | `Main.dc.html` | `.strip .isl` | `03`, `18` a `23` |
| Doca | `Main.dc.html` | `.dock .dk .tide .tip` | `03`, `18` a `23` |
| Ícones da área de trabalho | `Main.dc.html` | `.dico` | `03` |
| Janela e botões | `Main.dc.html` | `.win .wh .wt .caps` | `03`, `18` a `23` |
| Painel rápido e suas páginas | `Main.dc.html` | `.panel .tile .duo .qpg .qrow` | `05`, `06`, `07` |
| Menu de aplicativos | `Main.dc.html` | `.panel .find` | `08` |
| Visão geral | `Main.dc.html` | `.ovs .ovd .ovt .ovx` | `09` |
| Menus e diálogos | `Main.dc.html` | `.menu .dlg .veil` | protótipo |
| Medidor de volume e brilho | `Main.dc.html` | `.osd` | protótipo: Alt e `=` |
| Bloqueio e login | `Bloqueio.dc.html` | `.lk` e as que começam com `lk` | `01`, `02`, `04` |

## Aplicativos

| Aplicativo | Arquivo | Referência |
|---|---|---|
| Arquivos | `Arquivos.dc.html` | `24` |
| Navegador (externo; referência histórica) | `Navegador.dc.html` | `25` |
| Notas | `Notas.dc.html` | `26` |
| Galeria | `Galeria.dc.html` | `27` |
| Mídia | `Midia.dc.html` | `28` |
| Calendário | `Calendario.dc.html` | `29` |
| Relógio | `Relogio.dc.html` | `30` |
| Calculadora | `Calculadora.dc.html` | `31` |
| Terminal (externo; referência histórica) | `Terminal.dc.html` | `32` |
| Avisos | `Avisos.dc.html` | `33` |
| Configurações | `Ajustes.dc.html` | `10` a `17` |

As boas-vindas não existem no protótipo: a SPEC 0040 diz de onde vem cada parte delas.

Tamanho inicial e mínimo das janelas nativas: `dados/aplicativos.json` (`w`, `h`, `mw`, `mh`).

## Controles comuns

| Controle | Classe | Medidas principais |
|---|---|---|
| Botão | `.btn` (`.p` principal, `.d` perigo) | 36 de altura, raio 10, margem interna 15 |
| Botão de ícone | `.ib` | 34 × 34, raio 9, ícone 18 |
| Campo de texto | `.inp` | 36 de altura, raio 10, foco de 2 px no destaque |
| Interruptor | `.sw` | 44 × 26, bolinha 20, percurso 18 |
| Controle deslizante | `.rng` | trilho 6, bolinha 18 |
| Escolha em segmentos | `.seg` | 30 de altura, raio 8 dentro de 11 |
| Item lateral | `.nav` | 34 de altura, raio 9 |
| Folha de conteúdo | `.sheet` | raio `Theme.sheetRadius`, margem de 6 à direita e embaixo |
| Grupo de ajustes | `.set` e `.row` | raio 15, linha de 54 no mínimo |
| Equalizador | `.eqs` | trilho 4, bolinha 20, de −12 a +12 dB |

## Lógica que vale reler

Para aplicativos externos, preserve os slots, ícones genéricos e ações do shell; não porte suas janelas fictícias. A navegação de aplicativos, a disposição do desktop e a lista de janelas vêm dos adaptadores reais. Não reproduzir os dados simulados da tela de bloqueio em uma conta real.

- `orla-janelas.js`: `O.L()` com as contas de barra, doca e área útil; `O.STYLES` com os seis estilos; atalhos.
- `orla-core.js`: preferências (`DEF`), arquivos, avisos, contas.
- `orla-aparelhos.js`: estados de Wi-Fi, Bluetooth e som, incluindo os textos de cada passo. Cada saída de som lembra o próprio volume; ao perder o fone, a mídia pausa e o som volta aos alto-falantes.
- `orla-media.js`: sons do sistema e ordem dos filtros de áudio.
- `support.js` é só o motor do protótipo. Ignore.
