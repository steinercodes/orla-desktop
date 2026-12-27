# SPEC 0016 — Painel rápido, som e brilho

- Estado: implementada e verificada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 5 (Painéis e serviços reais), parte 1 de 5
- Depende de: SPECs 0012 a 0015
- ADRs relacionados: 0006 e 0008; 0010 a escrever nesta parte

## Problema e objetivo

O Orla ainda não controla nada do computador. O objetivo desta parte é o painel rápido da captura 05, com som, brilho, luz noturna e mídia reais, e a base que as outras três partes usam para falar com os serviços.

As quatro partes da Etapa 5:

1. Painel rápido, som, brilho, luz noturna e mídia (esta)
2. Rede e Bluetooth
3. Avisos, calendário e agenda
4. Energia, telas, armazenamento, permissões e aplicativos em segundo plano

## Escopo

**1. Painel rápido.** Botão na ilha da direita (ou na doca, sem barra), com os quadros que já têm função, volume, brilho, mídia e o acesso às Configurações. Os quadros de Wi-Fi, Bluetooth e Não perturbe entram com seus serviços, nas partes 2 e 3.

**2. Som.** Saída e entrada em uso, volume de cada uma, silenciar, volume por aplicativo, equilíbrio, som mono e equalizador de cinco faixas. Página Som do painel e seção Som das Configurações.

**3. Brilho** de cada monitor e **luz noturna**, com intensidade e horário.

**4. Mídia.** Título, artista e botões do que está tocando, em qualquer aplicativo que siga o padrão MPRIS.

**5. Medidor na tela** ao mudar volume, microfone ou brilho pelo teclado ou pela roda do mouse sobre a ilha.

**6. Teclas:** volume, silenciar, microfone e brilho, pelas teclas próprias do teclado e pelas combinações de `dados/atalhos.json`.

**7. Serviços da janela aninhada.** A sessão de desenvolvimento usa servidores próprios, e não mexe no som nem na rede da máquina. `tools/run-orla.sh --host-services` usa os da máquina.

**Fora do escopo**

- Sons de aviso, lixeira e alarme: parte 3 e Etapa 7. Aqui entra só o do volume.
- Resolução, posição e escala dos monitores: parte 4.
- Quadro de energia, bateria e botões Bloquear e Desligar: parte 4 e Etapa 6.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O painel tem lugar, tamanho e aparência da captura 05, nos seis estilos, até 1 px, com os quadros disponíveis | `shell_drawing` (`quickPartsMatch`, `quickPanelIsNextToItsButton`), nos seis estilos: até 1 px | Atendido |
| R2 | A saída, a entrada e o volume mostrados são os do servidor de som, e acompanham mudanças feitas por outro programa | `sound` (`readsTheServer`, `followsOtherPrograms`) e `shell_quick_page_of_the_sound` | Atendido |
| R3 | Volume, silenciar, troca de saída, volume por aplicativo e equilíbrio mudam no servidor de som | `sound` (`changesDevices`, `changesPrograms`, `keepsTheBalance`) e `shell_quick_volume_by_keyboard` | Atendido |
| R4 | Som mono e equalizador mudam de fato o sinal que chega à saída | `sound_filter`, com tons gravados na saída, e `shell_quick_equalizer` | Atendido |
| R5 | Aparelho que entra ou sai, servidor de som que cai e volta: o painel acompanha, sem travar nem mostrar estado antigo | `sound` (`devicesComeAndGo`, `serverComesBack`) e `shell_quick_sound_server_that_falls_and_returns` | Atendido |
| R6 | Sem servidor de som, sem monitor com brilho ou sem mídia, o controle some ou diz por que não funciona | `shell_quick_without_a_sound_server`, `brightness` (`withoutMonitors`) e `media` (`nothingPlays`) | Atendido |
| R7 | Brilho e luz noturna mudam a imagem; ao sair do Orla, o monitor volta ao que era | `brightness`, `night_light` e `shell_quick_night_light`: conferem o que o Orla pede ao KWin. A imagem só muda em monitor real | Parcial: falta o monitor real |
| R8 | O quadro de mídia mostra e comanda o aplicativo que está tocando, e some quando não há nenhum | `media` e `shell_quick_media` | Atendido |
| R9 | As teclas de volume, microfone e brilho agem e mostram o medidor, em todos os estilos, inclusive com janela em tela cheia | `shell_quick_keys`, `_key_that_is_held` e `_meter_over_a_full_screen` | Atendido |
| R10 | Tudo funciona só com o teclado, com foco visível, nomes acessíveis e contraste de 4,5:1 | `qml_quick`, `qml_settings`, `contrast` e medição das capturas, abaixo | Atendido |
| R11 | Nenhuma sessão de teste altera o som, a rede ou o brilho da máquina | Comparação de serviços, processos, preferências, som e rede: só mudou o que o proprietário abriu | Atendido |
| R12 | A interface não espera por serviço algum. Custo em repouso registrado | `shell_quick_sound_server_that_does_not_answer` e `measure_quick.py release`, abaixo | Atendido |
| R13 | `tools/check.sh` completo passando, sem resíduos | Execução em 2026-12-23 | Atendido |

## Decisões tomadas

| Assunto | Escolha | Alternativa recusada |
|---|---|---|
| Som | `libpulse`, falando com o PipeWire | API nativa do PipeWire: mais código para o mesmo resultado |
| Equalizador | Processo separado do próprio PipeWire, com o módulo de filtros. Só existe enquanto o equalizador não é plano | Mudar a configuração global do PipeWire: valeria para o GNOME também |
| Brilho | O do KWin, por monitor, com `libkscreen` | Falar direto com o monitor (DDC): exige permissão de sistema |
| Luz noturna | A do KWin, com o horário calculado pelo Orla | O horário do KWin depende de um serviço do Plasma que não está instalado |
| Aplicativos no volume | Os que estão usando som, e não três linhas fixas | As três linhas do protótipo são dos aplicativos simulados |

Nada precisa ser instalado: `libpulse`, `libpipewire` e `libkscreen` já estão na máquina.

## Riscos e recuperação

- **Mexer no som da máquina por engano:** a sessão aninhada recebe endereços próprios de som e de serviços do sistema. Um teste confere isso.
- **Volume alto de repente:** cada saída guarda seu próprio volume, no servidor de som. O Orla não passa de 100%, a não ser que a pessoa peça (SPEC 0044).
- **Equalizador que falha:** o som segue direto para a saída.
- **Brilho em zero:** o mínimo é 20%, como no protótipo.

## Plano

1. Sessão aninhada com serviços próprios.
2. Som: adaptador e testes contra um servidor de som próprio.
3. Painel, página Som, medidor e teclas.
4. Brilho e luz noturna.
5. Mídia.
6. Equalizador e som mono.
7. Seções Som e Tela das Configurações.
8. Medições, ADR 0010 e verificação completa.

## Evidências e limitações

`tools/check.sh` completo passou em 2026-12-23: três compilações, análise de C++ e QML, traduções e 190 testes em cada uma das versões de desenvolvimento, de entrega e com sanitizadores.

### Fidelidade (R1)

Mesma página no protótipo e no Orla, com os mesmos dados. Lugar e tamanho com até 1 px de diferença nos seis estilos. Diferença média de cor, de 0 a 255: painel 1,75, página Som 3,63 e medidor 3,34.

### Contraste e tamanho do texto (R10)

| Texto | Claro | Escuro |
|---|---|---|
| Secundário | 5,6 a 5,7:1 | 6,8 a 7,3:1 |
| Terciário | igual ao secundário | 4,6 a 4,9:1 |

Com letra a 135%, os textos do painel cabem.

### Medições (R12)

Versão de entrega, na RTX 4060 Ti, com `python3 tests/shell/measure_quick.py release`. Porcentagem de um núcleo:

| Situação | Shell | KWin |
|---|---|---|
| Painel fechado ou aberto, em repouso | 0,0% | 0,0% |
| Tecla de volume segurada por 100 passos | 8,4% | 3,6% |

- O painel aparece de 83 a 129 ms depois do clique.
- Memória do shell após 0, 25, 50, 75 e 100 aberturas: 246, 245, 245, 249 e 249 MiB.
- Filtro do equalizador, com som mono: 0,0% em silêncio, 1,1% tocando, 5 MiB.

### Diferenças em relação ao protótipo

- **Volume por aplicativo** lista quem está usando som, e não três aplicativos fixos.
- **Barra de volume** fica no centro da linha. No protótipo, está 2,7 px acima dele.
- **Clique em outro monitor** fecha o painel.

### Problemas que os testes acharam

1. A roda do touchpad sobre o botão de volume e sobre as áreas de trabalho não fazia nada. Corrigido.
2. Textos de alguns tamanhos ficavam 1 px acima do lugar. Corrigido. Defeito da SPEC 0011.
3. O inicializador seguia mesmo sem os serviços simulados. Agora ele para e diz o motivo.
4. As linhas das Configurações recalculavam a própria altura em círculo. Corrigido.
5. Um teste com dez janelas esperava um tempo fixo e falhava com a máquina ocupada. Agora espera pelo resultado.

### Limitações

- **Brilho e luz noturna não foram vistos num monitor real.** O KWin só muda a imagem fora da janela aninhada.
- **O som não foi ouvido nos aparelhos desta máquina.** Os testes usam um servidor de som próprio.
- Com equalizador ou som mono ligados, uma saída 5.1 toca em estéreo.
- O leitor de tela Orca lê o painel rápido na máquina virtual (SPEC 0037). A troca de aparelhos e o equalizador não foram ouvidos.
