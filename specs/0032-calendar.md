# SPEC 0032 — Calendário

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 7 (Aplicativos próprios), parte 7 de 9
- Depende de: SPECs 0014, 0018 e 0031
- ADRs relacionados: 0008, 0011

## Problema e objetivo

A sessão já mostra um mês, os feriados e "A seguir", mas não há como marcar nada. O Calendário cria, muda e exclui eventos deste computador, e a sessão avisa quando um deles começa.

## Escopo

1. **Aplicativo Calendário** (`org.orla.Calendar`), como em `design/Calendario.dc.html`: o mês, o dia escolhido e o formulário do evento.
2. **Eventos guardados** num arquivo iCalendar da pessoa, lido e escrito pela libical.
3. **Lembrete** na hora do evento, também com o aplicativo fechado.
4. **Os eventos no resto da sessão**: o mês do painel, "A seguir" na área de trabalho e o próximo evento na tela de bloqueio.
5. **Caminhos até o aplicativo**: "Abrir no Calendário" no painel, "A seguir" e o próprio aviso.

**Fora do escopo**, por não estarem no design: contas na internet, eventos que se repetem, duração, vários dias, convites e importação de arquivos.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a geometria e os textos do protótipo no mês, na lista do dia e no formulário, na janela inicial, na mínima e na grande | `qml_calendar_app` (`test_measures`, dez estados) e captura 29 | Atendido |
| R2 | Criar, mudar, arrastar para outro dia e excluir. O último passo pode ser desfeito | `events`; `qml_calendar_app` (`test_keyboard`, `_pointer`, `_dragging`) | Atendido |
| R3 | O arquivo é iCalendar válido, salvo por inteiro ou nada. O que outro programa escreveu nele e o Orla não mostra continua lá | `event_file`, `events` | Atendido |
| R4 | Um arquivo danificado não é apagado nem sobrescrito: a pessoa é avisada, e ele fica guardado ao lado | `events`; `qml_calendar_app` (`test_files`) | Atendido |
| R5 | Uma mudança aparece na sessão sem reiniciar nada | `shell_calendar_from_the_desktop_to_the_notice`, `_from_the_panel` | Atendido |
| R6 | O lembrete chega uma só vez, também depois de o shell reiniciar, de suspender, de mudar o fuso e de acertar o relógio | `reminders`; `shell_calendar_late`, `_from_the_desktop_to_the_notice` | Atendido |
| R7 | O painel, "A seguir" e o aviso abrem o Calendário no dia certo | `shell_calendar_from_the_panel`; `qml_calendar_app` (`test_requests`) | Atendido |
| R8 | A semana começa no dia escolhido em Configurações, e as horas seguem o formato de 24 ou 12 horas | `qml_calendar_app` (`test_preferences`), `agenda` | Atendido |
| R9 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste, sem movimento e economia | `qml_calendar_app` (`test_keyboard`, `_sizes`, `_contrast`, `_assistiveProgram`) | Atendido |
| R10 | Mil eventos não atrasam a janela nem a sessão de modo perceptível | Medição, abaixo | Atendido |
| R11 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Onde guardar | `~/.local/share/orla/calendar.ics`, só do dono | Dados da pessoa, num formato que outros programas leem |
| Quem escreve | Só o Calendário. A sessão lê e acompanha o arquivo | Sem serviço novo e sem disputa |
| Biblioteca | libical, já instalada | O documento de aplicativos pede uma biblioteca iCalendar consolidada |
| Hora do evento | A escrita, sem fuso: 10h continuam 10h em qualquer lugar | É o que o protótipo faz e o que a pessoa vê. Um evento de outro programa, com fuso, aparece na hora local |
| Cor | Propriedade `X-ORLA-COLOR` | As cores do Orla mudam com o tema e não têm nome no padrão |
| Lembrete atrasado | Até o fim do dia do evento, um aviso com a hora em que começou, sem repetir. De outro dia, nada | Avisar de manhã sobre a noite anterior não ajuda |
| Não perturbe | Vale para os lembretes | Como no protótipo. O temporizador é diferente, porque a pessoa acabou de pedi-lo |
| Excluir | Na hora, como no protótipo, com `Ctrl+Z` para trazer de volta | Protege o dado sem uma pergunta a mais |
| Data no formulário | Campo escrito, ou um clique no mês ao lado | O seletor do protótipo é do navegador |
| Muitos eventos num dia | Quantos couberem na célula, até o limite do protótipo, e "mais N" | No protótipo a janela inteira cresce e o botão de criar sai de vista |

## Projeto

| Parte | O que faz |
|---|---|
| `src/calendar` (`Orla.Calendar`) | Módulo novo, para onde vão a agenda e os feriados, hoje em `src/services` |
| `event_file` | Lê e muda o arquivo com a libical |
| `events` | Os eventos por dia, as mudanças, o desfazer e o acompanhamento do arquivo |
| `reminders` | No shell: espera o próximo evento e avisa |
| `day_text` | A data e a hora como a pessoa as escreve |
| `apps/calendar` | A janela |

## Segurança e privacidade

- O arquivo é entrada não confiável: tamanho, quantidade e comprimento dos textos têm limite.
- Os títulos não vão para os registros. Na tela de bloqueio valem as escolhas da SPEC 0022.

## Plano de testes

1. Unidade: arquivo ausente, vazio, danificado, enorme e de outro programa; fusos; lembretes com horas inventadas.
2. QML: o mês, a lista e o formulário por teclado e ponteiro; comparação com o protótipo.
3. Sessão aninhada: criar um evento, vê-lo nos outros lugares, receber o aviso e abrir por ele.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. O arquivo de eventos fica, e outros programas o leem.

## Evidências

Tudo em 2026-12-24, no computador do proprietário, com a sessão aninhada, eventos inventados e a pasta de dados de cada teste.

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Fidelidade

`tests/visual/make_calendar_reference.py` mede o protótipo em dez estados: o mês com cinco e com seis semanas, com a semana a partir de segunda, um dia livre, um título comprido, o formulário novo e o de edição, a janela mínima e a grande. O teste da janela confere cada texto, dia, evento, campo, cor e botão a menos de 1 px, e o tamanho e o peso das letras. O painel do relógio foi medido outra vez, agora com o botão "Abrir no Calendário".

### Medições

Versão de entrega, 1440 × 900, janela inicial, sem outro programa em uso.

| O que | Com 4 eventos | Com 1 000 eventos |
|---|---|---|
| Abrir | 0,31 s (0,31 a 0,39) | 0,50 s |
| Memória própria da janela | 58 MiB | 73 MiB |
| Mudar de mês | 29 ms de um processador | 52 ms |
| Mudar de dia | 20 ms | 36 ms |
| Criar um evento, com a mensagem | 140 ms na janela e 10 ms no shell | 330 ms na janela e 160 ms no shell |
| Janela e shell parados | 0,0% | 0,0% |
| Memória própria do shell | 258 MiB | 264 MiB |

### Diferenças em relação ao protótipo

| Protótipo | Orla | Motivo |
|---|---|---|
| Num dia cheio, o mês cresce, a janela inteira rola e "Novo evento" sai de vista | O dia mostra os que cabem e "mais N". Só cresce quando a janela já rola, por ser estreita | Conteúdo inalcançável |
| Data e hora com os seletores do navegador | Campos escritos ("24/12", "15h30"), setas para cima e para baixo, e o mês ao lado | Os seletores são do navegador |
| Texto dos eventos na cor pura | Com 7% da cor do texto | Coral, sol e maré ficavam entre 4,2 e 4,5 para 1, abaixo de 4,5 |
| Clicar noutro evento descarta o que está no formulário | Com algo escrito, o clique só muda o dia | Perda de dados |
| Excluir não tem volta | `Ctrl+Z` traz de volta | Perda de dados |
| Pelo teclado, cada dia é uma parada | Uma parada para o mês, setas entre os dias | Uso por teclado |

### Problemas que os testes acharam

1. O shell só criava os lembretes quando alguém abria um aviso. Nenhum lembrete chegava. Os testes de unidade não tinham como ver isso; o de sessão viu.
2. O arraste não achava o dia: a cópia do evento sob o ponteiro ficava na frente dele.
3. Quando a hora passava a 12 horas, ou quando o dia virava, o mês, "A seguir" e a tela de bloqueio continuavam com o texto antigo.
4. O clique num feriado da lista abria o formulário.
5. Itens repetidos dentro de uma coluna de textos trocavam de ordem quando a lista mudava. A correção está em `TextColumn`, que outras telas usam.
6. À meia-noite do último dia do mês, a janela pulava para o mês seguinte.
7. `KDirWatch` levava até 5 s para notar um arquivo substituído. Agora a pasta é acompanhada.

## Limitações

- Não há eventos que se repetem, com duração ou de vários dias, nem importação. Eventos assim, escritos por outro programa, continuam no arquivo. Os que se repetem não aparecem, e os outros aparecem no dia em que começam.
- De um título escrito por outro programa aparecem as primeiras 500 letras. O resto só se perde se a pessoa mudar o título por aqui.
- O computador suspenso não acorda para avisar. O lembrete chega quando ele volta, se ainda for o dia do evento.
- Se a sessão não for do Orla, os lembretes não chegam.
- Não foi testado com um leitor de tela real. Os testes conferem o que um deles receberia.
