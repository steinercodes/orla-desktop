# SPEC 0043 — Botão da sessão e Ajuda dentro do menu do Orla

- Estado: implementada em 2026-12-27, a pedido do proprietário; aguarda a revisão dele
- Data: 2026-12-27
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0012, 0019, 0024, 0026 e 0040

## Problema e objetivo

O menu do Orla, o da onda, juntava onze linhas: as do sistema e as de bloquear, trocar de conta, sair, suspender, reiniciar e desligar. O proprietário pediu, depois de usar o Orla, que essas seis fiquem num botão de engrenagem na ponta direita da barra. Pediu também que a Ajuda saia da barra para dentro do menu do Orla, só com o que é necessário.

## Escopo

1. **Engrenagem** no fim da barra, com as seis linhas, que saem do menu do Orla. Nos estilos sem barra, ela fica no fim da doca.
2. **Ajuda** como a última linha do menu do Orla, com um menu ao lado: Apresentação do Orla, Atalhos de teclado e Guia do Orla.
3. **Menu dentro de menu** nos menus do shell, que não existia.
4. **O "Texto de boas-vindas" sai.** A apresentação e o guia já dizem o que ele dizia. O que só ele dizia, sobre o botão direito, foi para o guia, numa parte nova sobre os menus.

**Fora do escopo:** mudar o rodapé do menu de aplicativos e do painel rápido, que continuam com os seus botões de desligar.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A engrenagem é a última da barra, ou da doca nos estilos sem barra, em qualquer borda. O menu abre ao lado dela, dentro da tela, e um segundo clique o fecha | `shell_menus_session_at_the_end`, `shell_drawing` (`measuresMatch`, seis estilos e quatro tamanhos) | Atendido |
| R2 | Só aparece o que o computador sabe fazer: sem bloqueio, sem outra conta ou sem suspensão, a linha não existe | `qml_desktop` (`test_menus`); na máquina virtual, `LockTest` (`test_3_menu_of_the_gear`), com as seis e o bloqueio de verdade | Atendido |
| R3 | O menu da Ajuda abre com o ponteiro parado na linha, com um clique, com a seta para a direita ou com Enter | `shell_menus_help_inside_of_the_menu`, `qml_shell` (`menuInsideOfAnother`) | Atendido |
| R4 | O ponteiro pode atravessar outras linhas no caminho até ele. Parado em outra linha, ele fecha | `shell_menus_help_inside_of_the_menu` | Atendido |
| R5 | Esc e a seta para a esquerda fecham só o menu de dentro, e o teclado volta para a linha dele | `shell_menus_help_inside_of_the_menu` | Atendido |
| R6 | Um leitor de tela ouve "Sessão e energia" no botão e sabe que a linha da Ajuda abre outro menu | `qml_shell` (`barIsReadAndUsedByKeyboard`, `menuInsideOfAnother`) | Atendido |

## Referência visual

O protótipo tem as seis linhas no fim do menu do Orla, a Ajuda como palavra na barra, e nenhum menu dentro de outro. `design/` continua intocado: `tests/visual/shell.js` esconde a Ajuda e põe a engrenagem na cópia que é medida, e o Orla é comparado com ela.

| Peça | Origem |
|---|---|
| Engrenagem | `gear`, que já existia nos símbolos do protótipo sem uso. Na barra, um botão de `.isl`; na doca, um `.ib`, como o da visão geral |
| Símbolo da Ajuda | Novo: o círculo e o ponto de `info`, com uma interrogação |
| Menu de dentro | O mesmo `.menu`, a 6 px do outro (`Theme.menuPadding`), com a primeira linha na altura da que o abriu |
| Seta da linha | `right`, no lugar em que ficam as teclas |
| Demora para abrir e fechar | 260 ms, a do painel de divisões das janelas (`Theme.menuBranchDelay`) |

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| As seis linhas | Mudam de lugar | Repeti-las nos dois menus: o pedido era aliviar o do Orla |
| Configurações | Continuam no menu do Orla e no painel rápido | Uma engrenagem costuma levar a elas, mas o pedido foi só das seis linhas |
| O menu de dentro | Na mesma janela do outro | Uma segunda janela disputaria o teclado e o fechamento com a primeira |
| Espaço na doca | Mais 37 px reservados para o estado do sistema | Sem isso, muitos aplicativos encostariam na hora |
| Opção "Menu Janela" das Configurações | Agora "Menus Ir e Janela", que é o que ela esconde | A Ajuda continua acessível com ela desligada |

## Limites conhecidos

- Nos estilos sem barra não há menu do Orla, e a apresentação e os atalhos se abrem pelas Configurações. O fim da apresentação agora aponta para lá, e não para a barra.
