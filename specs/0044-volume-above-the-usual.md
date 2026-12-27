# SPEC 0044 — Volume acima de 100%

- Estado: implementada em 2026-12-27, a pedido do proprietário; aguarda a revisão dele
- Data: 2026-12-27
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0014 e 0016

## Problema e objetivo

Há vídeos e chamadas gravados baixo demais, e alto-falantes fracos. O proprietário pediu que o volume de saída possa passar de 100%. O servidor de som já aceita isso; o Orla parava em 100%.

## Escopo

1. **Opção "Volume acima de 100%"**, desligada de fábrica, em dois lugares: na página Som do painel rápido, embaixo das saídas, e em Configurações, Som, Saída.
2. **Com ela ligada**, o volume da saída vai até 150% no painel rápido, nas Configurações, nas teclas e na roda do mouse sobre a barra.
3. **Um traço marca os 100%**, e a parte acima dele tem outra cor, no controle e no medidor que aparece ao usar as teclas.

**Fora do escopo:** volume de cada aplicativo, do microfone, dos avisos e do aplicativo Mídia, que continuam até 100%.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | De fábrica, nada muda: nenhum controle do Orla passa de 100% | `sound` (`goesAboveTheUsual`), `shell_quick_keys` | Atendido |
| R2 | Com a opção ligada, a saída vai até 150%, com o equilíbrio entre os lados mantido | `sound` (`goesAboveTheUsual`, `changesDevices`) | Atendido |
| R3 | Desligar a opção traz para 100% a saída em uso que estava acima. Uma que estava muda continua muda | `sound` (`goesAboveTheUsual`) | Atendido |
| R4 | As teclas e a roda param uma vez em 100% no caminho, na ida e na volta | `shell_quick_volume_above_the_usual` | Atendido |
| R5 | Com o ponteiro, o controle se prende aos 100% perto do traço. Pelo teclado, passa por todos os valores | `qml_quick` (`volumeAboveTheUsual`) | Atendido |
| R6 | A opção e o valor são lidos por um leitor de tela | `qml_quick` (`volumeAboveTheUsual`, `pageOfTheSound`) | Atendido |

## Referência visual

O protótipo não tem nada disso. A linha da opção é uma `.qrow`, como a do microfone, e `tests/visual/shell.js` a acrescenta à cópia que é medida. O traço tem 2 × 14 px, menos que os 18 px do botão do controle, que o cobre em 100% (`Theme.sliderMarkWidth`, `Theme.sliderMarkHeight`). A parte acima usa `Theme.danger`, a cor que o protótipo dá ao que pede cuidado.

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| Ligada ou desligada | Desligada | Ligada para todos: acima de 100% o som pode distorcer, e um toque a mais assusta com fones |
| Limite | 150% | O que GNOME e Plasma usam. Mais que isso só distorce |
| Onde se guarda | `[Sound] Amplified`, com as outras preferências de som | Por saída: mais uma coisa para explicar, e cada saída já guarda o seu volume |

## Limites conhecidos

- Outro programa pode pôr a saída acima de 100% com a opção desligada. O controle do Orla então aparece cheio, e a primeira mudança traz a saída para 100%, como já era.
