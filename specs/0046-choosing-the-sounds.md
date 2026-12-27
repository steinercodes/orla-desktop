# SPEC 0046 — Escutar e desligar os sons

- Estado: implementada em 2026-12-27; aguarda a revisão do proprietário
- Data: 2026-12-27
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0016, 0040 e 0045

## Problema e objetivo

Pedido do proprietário: escutar e desligar os sons do sistema, nas Configurações e na tela de boas-vindas. Antes só se ouviam três deles nas Configurações, e só se desligavam todos juntos.

- **Configurações, Som, Sons do sistema.** Uma linha para cada momento, com o botão de escutar e o interruptor próprio. "Tocar sons" continua valendo para todos. Trocar o timbre já toca uma amostra.
- **Boas-vindas.** Um passo novo, "Quer ouvir o Orla?", depois do conforto: liga ou desliga todos, escolhe o timbre e escuta cada som.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Cada som pode ser desligado sozinho, a escolha fica guardada, e a área de trabalho obedece na hora | `shell_settings_sounds`, gravando a saída; `sound` (`playsWhatThePersonWants`, `preferences`), `qml_settings` (`soundsOfTheSystem`) | Atendido |
| R2 | Escutar funciona também com os sons desligados, porque foi pedido na hora | `sound` (`playsWhatThePersonWants`), `shell_welcome_sounds` | Atendido |
| R3 | Nas boas-vindas, cada botão toca o som que promete, e desligar vale na hora para a área de trabalho | `shell_welcome_sounds`, gravando a saída | Atendido |
| R4 | O passo só existe quando há uma placa de som. Se ela some com a pessoa nele, ele fica até ela sair | `qml_shell` (`welcomeWithSounds`), `sound` (`computerWithoutAnyDevice`) | Atendido |
| R5 | Com o computador mudo, nada toca, e a tela diz por quê | `sound` (`playsWhatThePersonWants`) | Atendido |
| R6 | Usa-se tudo pelo teclado, e um leitor de tela ouve o que cada botão toca | `qml_shell` (`welcomeByKeyboard`, `welcomeWithSounds`), `qml_settings` | Atendido |

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| Nas boas-vindas, desligar um a um | Não. Só todos, com a indicação de onde fica o resto | Oito interruptores ali: o passo é para conhecer, não para ajustar |
| Aparelho Bluetooth | Conectar e sair são uma linha só, e tocam um depois do outro | Duas linhas quase iguais |
| O que se guarda | A lista dos desligados (`[Sound] Silenced`) | A dos ligados: um som novo, de uma versão futura, nasceria desligado |
| Computador sem placa de som | A saída que o PipeWire inventa (`auto_null`) deixa de aparecer como aparelho | Mostrá-la: ninguém a ouve |

## Referência visual

O protótipo tem, em Configurações, uma linha "Ouvir" com três botões. O pedido a substitui por uma linha para cada som, com o interruptor e o botão de ícone que as outras páginas já usam. O passo das boas-vindas usa os mesmos cartões e botões. Nenhum valor visual novo.
