# SPEC 0035 — Distribuição

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0021 e todas as que instalam arquivos
- ADRs relacionados: 0002, 0009, 0014, 0019

## Problema e objetivo

O Orla só existe dentro da pasta do projeto. Para ser usado, precisa de um pacote que entre e saia sem deixar rastros, conviva com as outras sessões e continue utilizável quando o sistema se atualiza antes dele, o que no CachyOS acontece toda semana.

## Escopo

1. **Pacote** `orla-desktop`, montado sem privilégios a partir do repositório, com as dependências certas.
2. **Instalar, atualizar, voltar à versão anterior e remover**, com as preferências e os arquivos da pessoa preservados.
3. **Sistema mais novo que o Orla**: aviso na atualização, sessão que abre com o que serve, e uma janela de recuperação quando nada serve.
4. **Ensaio de atualização**: o Orla já montado contra os pacotes novos do sistema, antes de instalá-los.
5. **Verificação contínua**: tudo isso dentro de `tools/check.sh`.

**Fora do escopo:** publicar em repositório ou no AUR, assinar pacotes, serviço de CI na internet (não há repositório remoto), troca do gerenciador de login e a instalação de verdade no computador do proprietário, que depende de autorização.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O pacote é montado por um usuário comum, com um comando, e traz exatamente os arquivos conhecidos, todos em `/usr`, do administrador, sem permissão especial e sem dados de quem montou | `ContentsTest` | Atendido |
| R2 | Todo pacote que fornece uma biblioteca ou módulo QML usado está nas dependências, e todas existem nos repositórios | `ContentsTest.test_dependencies` | Atendido |
| R3 | Instalado numa cópia do sistema, sem conflito de arquivos, a sessão abre e os nove aplicativos abrem. As outras sessões continuam na lista | `SystemTest` | Atendido |
| R4 | Atualizar e voltar à versão anterior troca os arquivos certos, e a sessão abre com as mesmas preferências, inclusive as que esta versão não conhece | `SystemTest` | Atendido |
| R5 | Remover deixa o sistema como estava e não toca em nada da pessoa | `SystemTest` | Atendido |
| R6 | Nenhuma versão é fixada. Quando o KWin ou uma biblioteca não servem mais, a atualização segue e quem atualiza é avisado | `SystemTest.test_does_not_fit` | Atendido |
| R7 | Com os efeitos recusados pelo KWin, a sessão abre e um aviso diz por quê | `session_older_than_the_compositor` | Atendido |
| R8 | Um shell que não abre leva a uma pergunta, e não a uma tela preta. Falta de biblioteca é reconhecida na hora, pelo nome | `supervisor`, `shell_failures_*` | Atendido |
| R9 | O Orla montado antes de uma atualização real do sistema abre depois dela | `SystemTest.test_update_of_the_system` | Atendido |
| R10 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quantos pacotes | Um | ADR 0019 |
| Versões | Nenhuma fixa, só mínimos | ADR 0019 |
| Origem | Os arquivos do repositório como estão, inclusive os ainda sem commit | Não há versão publicada de onde baixar |
| Cópia do sistema | Camadas do `bwrap` sobre o `/usr` e o `/etc` reais, sem rede, sem barramentos e sem a pasta pessoal | Mesmo sistema em uso, sem máquina virtual e sem privilégios |
| Ganchos do `pacman` na cópia | Só os que respondem a arquivos do Orla | Outros fazem instantâneos do disco ou refazem o carregador de inicialização |
| Depois de seis quedas seguidas | Perguntar, em vez de tentar de 30 em 30 s numa tela preta | A pessoa não tinha como sair. Muda a SPEC 0012, R9 |
| Fechar a pergunta sem responder | Nova tentativa em 30 s, no modo seguro | Era o comportamento anterior |
| Terminal na recuperação | O primeiro encontrado, a começar pelo Alacritty | A preferência depende de partes que podem estar ausentes |
| Licença | Não escolhida: `LicenseRef-not-chosen-yet` | É do proprietário. Escolhida depois, na SPEC 0041 |
| CI | `tools/check.sh`, no computador | Não há repositório remoto. Um arquivo de serviço nunca executado não provaria nada |

## Referência visual e estados

O design não tem estas duas situações. O aviso usa o cartão de avisos existente. A janela de recuperação usa o diálogo do design (`DialogBody`) dentro de uma janela comum, para que os aplicativos abertos continuem alcançáveis: título, explicação, o que falta, "Abrir o terminal", "Sair da sessão" e "Tentar de novo", com foco inicial na última e uso completo por teclado.

## Arquitetura

| Parte | Função |
|---|---|
| `packages/orla-desktop/PKGBUILD` | Construção e dependências |
| `packages/orla-desktop/orla-fit` e `orla-fit.hook` | Avisam, depois de uma atualização, quando o Orla precisa ser montado de novo |
| `packages/build.sh` | Reúne os arquivos do repositório e chama o `makepkg` |
| `src/services/compositor_parts` | Pergunta ao KWin quais partes do Orla ele carregou, 8 s após o início |
| `src/session/missing_libraries` | Pergunta ao carregador do sistema quais bibliotecas faltam a um programa, sem executá-lo |
| `src/recovery` | A janela de recuperação. Depende só do Qt, do KConfig e do módulo visual |
| `tests/package` | A cópia descartável do sistema e os testes do pacote |

## Riscos, segurança e recuperação

- Nada é instalado, e nenhum comando é executado com privilégios. Dentro da cópia o `pacman` pensa ser o administrador, mas fora dela é o usuário comum, sem acesso de escrita ao sistema.
- Remover o pacote é o retorno. A remoção é testada, e as outras sessões não dependem dele.
- O gancho roda como administrador em um computador de verdade. Por isso só lê, não recebe entrada e sempre termina com sucesso.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### O pacote (R1 a R6)

13 MB, 47 MB depois de instalado, montado em cerca de 5 minutos. Os testes do pacote levam 1 minuto e meio:

1. **Instalar.** O `pacman` da cópia confere conflitos com todos os pacotes deste computador e não acha nenhum. A sessão abre, e os nove aplicativos também.
2. **Atualizar** para um pacote que diz ter sido feito para outro KWin, com um arquivo a mais e um a menos. O arquivo novo chega, o antigo some, o gancho avisa, e a sessão abre com o tema e o destaque escolhidos.
3. **Voltar** à versão anterior. Uma preferência desconhecida, deixada por uma versão mais nova, continua no arquivo.
4. **Remover.** Do sistema da cópia só mudaram quatro índices que o próprio `pacman` refaz, sem o Orla neles. A pasta da pessoa ficou igual, byte a byte.

### Ensaio com uma atualização real (R9)

Em 2026-12-24 havia 150 atualizações pendentes neste computador. 130 foram baixadas para uma pasta temporária, com a assinatura conferida, e 48 foram aplicadas na cópia: as que têm relação com o Orla, entre elas o KWin recompilado (`6.8.4-2.1` para `6.8.4-3.1`), a Mesa 26.3.3, o systemd 263 e a GLib 2.90.3. O gancho avisou sobre o KWin, e o Orla montado antes abriu com os cantos e a visão geral.

Ficaram de fora o kernel, o driver da NVIDIA, navegadores e programas sem relação. Nada foi instalado no computador, que continua com as atualizações pendentes.

### Sessão mais antiga que o sistema (R7, R8)

- Com os dois efeitos recusados, a sessão abre e o aviso "O Orla precisa de uma atualização" aparece cerca de 8 s depois.
- Com o shell encerrado seis vezes, a janela de recuperação aparece sobre os aplicativos, que continuam abertos. `Enter` traz o shell de volta no modo normal.
- Com um programa ao qual falta mesmo uma biblioteca, a pergunta chega de imediato e diz o nome dela. Se nem a recuperação puder ser carregada, a sessão termina com código 5.

### Problemas que os testes acharam

- **Tela preta sem saída.** Um shell que não abria era tentado de 30 em 30 s para sempre.
- A lista de arquivos instalados não tinha o aplicativo Mídia.
- O painel rápido tinha ficado 2,3 px mais baixo que o do protótipo na parte anterior.
- Com o computador ocupado, um recorte arredondado podia ser desenhado antes do conteúdo e ficar vazio até a próxima mudança.
- Um teste morto pelo limite de tempo deixava a sessão aninhada aberta. Havia dez delas, de dias anteriores. Agora um vigia as encerra.
- **`tools/run-orla.sh` não abria.** Os serviços simulados passaram a dizer mais um nome, que o inicializador recusava. Corrigido isso, eles terminavam logo depois da abertura, e a janela ficava sem rede e som. Os testes os montavam por outro caminho. Isso só apareceu ao abrir o Orla à mão, e agora `shell_session_opens_stays_and_leaves` usa o mesmo caminho.
- **Fechar a janela do Orla reabria o shell sem compositor**, que falhava e deixava um registro de queda. O supervisor agora espera uma resposta do compositor antes de reabrir. Se ele não existe mais, a sessão termina (`supervisor`, `shell_failures_closed_window_of_the_session`).
- Um navegador aberto por um teste podia continuar vivo depois dele. Havia dois. Quem encerra a sessão de teste agora os encerra também.

### Revisão independente

Três revisões só de leitura, feitas por quem não escreveu o código, acharam 21 defeitos que os testes não viam. Todos foram conferidos e corrigidos em 2026-12-24.

| Defeito | Correção | Prova |
|---|---|---|
| Um aplicativo isolado com permissão para mostrar avisos alcançava as interfaces internas do shell: lista de avisos, bloqueio e monitores | As interfaces internas têm uma conexão própria no barramento (`src/services/own_bus`) | `shell_session_interfaces_of_orla_are_apart` |
| Um `Enter` já em andamento aceitava a escolha de arquivos que acabou de aparecer | A resposta só vale depois de 0,6 s, como nas outras perguntas do portal | `qml_chooser` (`strayKeys`, `strayEnterWhileSaving`) |
| Uma pasta de ícones enorme, indicada por outro programa, travava o shell | A busca conta tudo o que há na pasta e dura até 200 ms | `background` (`endlessFolder`) |
| Trocar de conta durante a conferência da senha deixava a entrada em "Verificando…" para sempre | A conversa anterior é abandonada na hora | `login` (`changesAccountWhileItIsChecked`) e `qml_lock_session` |
| Uma sessão de captura encerrada antes da resposta do KWin deixava o aplicativo sem resposta | A resposta agora é "cancelado", e nada fica compartilhado | `portal_sharing_session_that_closes_before_the_picture`, que repete a corrida seis vezes |
| "Juntar" pastas com "Fazer o mesmo com os próximos" também substituía os arquivos de dentro | As respostas para pastas e para arquivos são separadas | `file_operations` (`foldersTogetherForAll`) |
| A primeira tecla numa nota apagava o texto que esperava ser recuperado | A nota só aceita mudanças depois da decisão | `note_document` (`recovers`, `draftFollowsItsFile`) |
| O modo seguro apagava os papéis de parede da pessoa | Ele não limpa nada nem guarda lugares de ícones | `picture_file` (`safeModeKeepsEveryCopy`) |
| "Excluir de vez" podia dizer o nome de outro item | A pergunta só fala do que vai ser apagado | `qml_files` (`eraseNamesWhatGoes`) |
| Sair ou desligar cortava uma cópia em andamento | A saída espera. Depois de 5 s explica o motivo, e um segundo pedido sai assim mesmo | `shell` (`leavingWaitsForTheFiles`) |
| Uma mudança na pasta fechava o campo em que a pessoa escrevia um nome | As mudanças esperam o nome terminar | `file_list` e `qml_files` (`renameWhileTheFolderChanges`) |
| Se um atalho falhava, os que a pessoa trocou voltavam ao padrão a cada sessão | Só o que falhou é tentado de novo. Em teclados como o francês, os números das áreas têm prioridade | `shortcuts` |
| O calendário cortava em 200 letras títulos escritos por outro programa | Um só limite, de 500, para a leitura e o formulário | `events` |
| A visão geral aberta podia cobrir a tela de bloqueio | Ela fecha antes de o KWin bloquear, não abre com a tela bloqueada e nunca esconde essa janela | **Só pelo código.** Falta o bloqueio de verdade |
| O UDisks2 não começava quando ninguém o tinha chamado | O Orla o chama | `woken` (`discs`) |
| Ligar um cabo durante a entrada numa rede sem fio cancelava a entrada | Só contam os avisos da própria placa | `network` (`cableWhileJoining`) |
| Depois de uma falha do KWin, o shell podia continuar com a lista de janelas antiga | O shell termina com o KWin, e o supervisor abre outro | `session_compositor_fails` |
| Uma resposta atrasada deixava a visão geral aberta sem dono | O shell manda fechar | `overview` |
| Um programa que só tirava o ícone continuava na lista de segundo plano | O Orla confere os ícones antigos e acompanha o nome de cada um | `background` (`leavesWithoutItsProgram`, `givesItsNameBack`) |
| Desligar e ligar o equalizador depressa o deixava sem efeito | O programa só recomeça quando o anterior terminou | `filter_program` |
| Um serviço que demorava na primeira resposta ficava como ausente até a sessão seguinte | O Orla pergunta de novo depois de 2 s | `woken` (`slow`) |

As revisões não cobriram o controle de mídia por outros programas nem a leitura das permissões dos portais. Quem escreveu o código releu essas duas partes e achou mais um defeito: outro programa podia mandar ao Mídia um volume que não é um número. Agora ele é ignorado (`media_player`).

### Limitações

- O aceite do roteiro, "instalar em CachyOS limpo, entrar, sair, atualizar e desinstalar", foi cumprido na máquina virtual (SPEC 0037). O pacote ainda não foi instalado num computador físico.
- **Resolvido na SPEC 0041, em 2026-12-26.** A licença do projeto não foi escolhida, e a procedência dos ícones, do logotipo e dos dez papéis de parede não está confirmada. Até lá o pacote é só para uso próprio. As partes que rodam dentro do KWin exigem licença compatível com a GPL-2.0 ou posterior.
- O pacote sai otimizado para o processador deste computador.
- Depois de um KWin com outro número, alguém precisa montar o Orla de novo. Não há repositório que o entregue pronto.
