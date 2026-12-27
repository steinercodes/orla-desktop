# SPEC 0045 — Os sons que faltavam do protótipo

- Estado: implementada em 2026-12-27; aguarda a revisão do proprietário
- Data: 2026-12-27
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0016, 0017 e 0022

## Problema e objetivo

O proprietário lembrou que o protótipo emitia sons e perguntou se o Orla os tem. A conferência, feita em `O.sfx` de `design/orla-media.js` e em cada lugar que o chama, mostrou que faltavam quatro momentos. Nenhuma especificação os tinha excluído.

| Som no protótipo | Quando toca | No Orla |
|---|---|---|
| `notice` | Chega um aviso | Já tinha |
| `trash` | Algo vai para a lixeira ou é apagado de vez | Já tinha |
| `vol` | Muda o volume | Já tinha |
| `link` | Um aparelho Bluetooth conecta | Já tinha |
| `alarm` | Acaba o tempo do relógio | Já tinha |
| `open` | Abre uma janela | **Novo** |
| `enter` | A pessoa entra ou desbloqueia | **Novo** |
| `nope` | Senha errada | **Novo** |
| `unlink` | Um aparelho Bluetooth é desconectado | **Novo:** o som existia, e ninguém o tocava |
| `key` | Cada número do PIN | Não se aplica: o Orla não tem PIN |

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Cada janela que abre toca uma vez, de qualquer aplicativo. O que acontece com ela depois, não | `shell` (`windowsThatOpenAreTold`), `shell_quick_sound_of_a_window_that_opens` | Atendido |
| R2 | Nada toca pelas janelas que já existiam quando o shell volta, nem pelas que abrem junto com a sessão | `shell_quick_sound_of_a_window_that_opens`; `SoundTest` na máquina virtual | Atendido |
| R3 | Senha errada e desbloqueio têm cada um o seu som. A entrada na sessão tem o do desbloqueio | `shell_lock_shows_what_was_chosen`; `SoundTest`, com o bloqueio de verdade | Atendido |
| R4 | O desligar de um aparelho Bluetooth, pedido no Orla, tem o seu som | `bluetooth` (`connectsAndDisconnects`) para o sinal | Atendido |
| R5 | "Tocar sons" desligado, ou a saída muda, cala todos | `shell_quick_sound_of_a_window_that_opens` | Atendido |

Os testes gravam a saída de um servidor de som simulado e reconhecem cada som pelas notas que ele tem (`tests/support/listener.py`).

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| Quem toca o da senha errada | O shell, a pedido da tela de bloqueio, pelo mesmo canal dos botões de música | A própria tela de bloqueio: poria um servidor de som dentro do programa que guarda a senha |
| O que a tela de bloqueio conta | Só que uma resposta foi recusada | Nada sobre a senha vai para o shell, como antes |
| Tela de entrada do Orla | Sem som de senha errada | Ela roda antes da sessão da pessoa, sem as preferências nem o servidor de som dela |
| Quando toca o de entrar | Quando existe uma saída de som, por até 10 s | Assim que o serviço de som responde: ele pode ainda não ter achado a placa, e o som se perdia |
| Primeiros 3 s do shell | Sem o som de abrir | O protótipo também não toca antes de a pessoa agir |

## Máquina virtual

A janela que `tests/vm/person.py` abre para uma pessoa toca nas caixas de som do computador, só na saída: o microfone do computador nunca chega a ela. As máquinas dos testes continuam mudas.
