# SPEC 0047 — Revisão completa

- Estado: implementada em 2026-12-27; aguarda a revisão do proprietário
- Data: 2026-12-27
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: todas as anteriores

## Problema e objetivo

Pedido do proprietário: revisar tudo atrás de erros, regressões e problemas de desempenho. A revisão teve três frentes:

1. **Leitura de todo o código**, dividido em sete partes, cada uma por um revisor que não escreveu aquele trecho. Só entrou na lista o que foi reproduzido, ou provado pela leitura com o caminho completo.
2. **Comparação com versões anteriores**, para encontrar o que uma mudança posterior estragou.
3. **Medição**: abertura, memória, repouso, quadros e, pela primeira vez, a memória depois de muitas repetições.

Foram 46 problemas: 44 na leitura e dois na verificação completa da versão 0.1.1. Nenhum apaga arquivos nem trava a sessão. Dois são graves: um de segurança, no bloqueio, e um de som.

## O que foi encontrado e corrigido

### Graves

| Problema | Correção | Teste |
|---|---|---|
| Com a tela bloqueada, `Ctrl+V` colava no campo da senha o que tinha sido copiado na sessão, e o botão de olho o mostrava | O campo não cola, não copia e não aceita o botão do meio, nas duas telas de bloqueio | `qml_lock_scene` (`what_was_copied_does_not_come_in`), VM `LockTest` (`what_was_copied`) |
| Ao tirar o fone, a música seguia nas caixas de som, se o fone estivesse em uso havia mais de 2 s | O tempo de despedida conta a partir da saída do fone, e não da entrada | `sound` (`phonesThatLeave`) |

### Sessão e bloqueio

| Problema | Correção | Teste |
|---|---|---|
| Bloquear a tela podia apagar o que a pessoa tinha copiado | A marca com que o bloqueio esvazia a área de transferência é reconhecida | `clipboard_keeper` (`screenThatLocks`), VM `LockTest` |
| Depois de acordar, as horas dos avisos no bloqueio ficavam até um minuto atrasadas | O bloqueio segue o mesmo relógio da barra | VM, à mão |
| O que a pessoa escolheu para abrir com a sessão abria duas vezes: pelo Orla e pelo systemd | O arquivo diz ao systemd que não é com ele. Os de versões anteriores são corrigidos na primeira sessão | `launcher`, VM `SessionTest` (`opens_with_the_session`) |
| Uma atualização do Qt podia impedir o Orla de abrir, sem ninguém dizer por quê | A conferência depois de cada atualização, e a tela de recuperação, veem também o que sumiu de dentro de uma biblioteca | `supervisor` (`missing_symbol`), `install` |
| `packages/build.sh PASTA` apagava `PASTA/work` sem olhar | Usa uma pasta própria, de nome novo | Uso |

### Serviços

| Problema | Correção | Teste |
|---|---|---|
| Depois de uma sessão encerrada à noite, a tela amanhecia quente e ficava assim o dia todo | O estado é gravado também na entrada | `night_light` |
| O tema por horário e a luz noturna não seguiam a troca de fuso | Seguem | `appearance`, `night_light` (`anotherZone`) |
| Um horário escrito como "7:30" era descartado em silêncio | Aceita as formas que o Calendário aceita | `night_light` |
| A mudança de um monitor não voltava sozinha se ele fosse desligado e ligado durante os 15 s | O monitor é reconhecido pelo conector, e os valores voltam quando ele volta | `displays` (`unpluggedAndBack`) |
| O modo avião ligava o Wi-Fi sozinho quando o Bluetooth aparecia depois | O que aparece ligado encerra o modo, sem ligar o resto | `airplane` (`lateBluetooth`) |
| Escolher outra rede durante uma conexão deixava salva a primeira, que nunca funcionou | A primeira é apagada | `network` (`choosesAnother`) |
| O servidor de nomes não mudava em redes com IPv6 desligado | Só vai para o que a rede usa | `network` (`nameServer`) |
| Um ponto de acesso que não começava voltava a "desligado" sem uma palavra | A falha é dita, e `dnsmasq` entra nas dependências opcionais | `hotspot` (`endsBeforeItWorks`) |
| Um programa ocupado ao entrar nunca aparecia na barra | O Orla volta a perguntar | `background` (`busy`) |
| Depois de o shell reabrir, um programa podia trocar ou fechar o aviso de outro | Os números não se repetem entre uma execução e outra | `notices` (`history`) |
| A última linha de uma imagem de aviso podia ser lida até 3 bytes além do fim | A linha é completada antes | `notices` (`pictures`) |
| Uma pasta de rede muda, dentro da pasta pessoal, congelava as Configurações | A contagem não entra em outros sistemas de arquivos | `storage` (`otherDiscs`) |

### Área de trabalho

| Problema | Correção | Teste |
|---|---|---|
| Uma janela aberta já maximizada não se restaurava depois de ocupar um lugar | Ganha um tamanho livre de dois terços da área | `shell_windows_window_that_opened_maximized` |
| Uma janela solta no alto do segundo monitor podia maximizar no primeiro | Vai primeiro para o monitor do ponteiro | `shell_windows_places_with_three_monitors` |
| **Regressão:** solto ao lado da marca, o volume saía de 100% | Fica no que foi mostrado | `qml_quick` (`volumeAboveTheUsual`) |
| Aplicativos com parêntese, apóstrofo ou `&` no nome do arquivo não podiam ser fixados | Só se recusa o que a lista guardada não comporta | `desktop` |
| O navegador ou terminal padrão podia aparecer duas vezes na dock ou nos favoritos | Os dois nomes são um só | `shell` |
| Uma área recusada pelo KWin fazia a seguinte levar uma janela antiga | O pedido só vale para a área que ele criou | `shell` |
| Trocar o papel de parede duas vezes seguidas piscava, e às vezes ficava o errado | A troca anterior termina antes | Quadro a quadro |
| O progresso de uma cópia e os avisos que ficam não voltavam depois de o monitor sair | Voltam no que sobrou | `shell_notices_monitor_that_goes_away` |
| Mudar a borda da doca duas vezes em seguida, como com uma tecla segurada nas Configurações, podia deixá-la fora da tela até a mudança seguinte | A superfície recusa um tamanho que é da borda anterior | `shell_layout_edge_that_changes_twice` |
| No calendário da barra, o teclado se perdia ao trocar de mês | Fica no mesmo lugar do mês novo | `qml_notices` (`monthByKeyboard`) |
| Conta indefinida na luz da água das boas-vindas | Corrigida | Capturas |

### Aplicativos

| Problema | Correção | Teste |
|---|---|---|
| **Arquivos:** "Duplicar" punha as cópias de várias pastas na primeira | Cada uma fica ao lado do original | `file_operations` (`severalFolders`) |
| Levar à lixeira uma pasta e algo de dentro dela parava no meio, com um erro falso | O que está dentro vai com ela | `file_operations` (`folderAndWhatIsInside`) |
| Os resultados da busca não mudavam depois de apagar, renomear ou mover | Mudam na hora, sem piscar | `file_list` (`search`) |
| Um nome gravado por outro sistema, fora do UTF-8, não aparecia | Aparece, com o motivo de não poder ser usado | `file_operations` (`unreadableName`) |
| Mudar só maiúsculas em pendrives criava "Nota 2.txt" | Muda só o nome | `file_operations` (`sameByAnotherWay`) |
| "Substituir" o mesmo arquivo por outro caminho perguntava sem fim | Fica com outro nome, como na própria pasta | `file_operations` (`sameByAnotherWay`) |
| **Notas:** cada gravação perdia as permissões por pessoa e as etiquetas do arquivo | São mantidas | `note_text` (`keepsWhatIsNoted`) |
| `Shift+Enter` gravava um sinal que outros editores não entendem | Grava uma linha comum | `qml_notes_app`, `qml_fields` |
| Gravava o que depois se recusava a abrir | Recusa antes, com o motivo | `note_text` (`tooMuch`, `signsOfTheEditor`) |
| Um arquivo que sumia e voltava ficava sem gravar | O que foi escrito vai para ele | `note_document` (`backWithSomethingWritten`) |
| "Ata 27.12" perdia o `.txt` e saía da lista | Só conta como tipo o que é um tipo | `qml_notes_app` (`rename`) |
| **Calendário:** apagar a data com Backspace levava o evento para 2020 | O ano é o do mês aberto | `qml_calendar_app` (`mistakes`) |
| **Configurações:** se um programa parava de tocar durante um arraste, mudava o volume de outro | O arraste fica com quem começou | `qml_settings` (`rowsThatMove`) |
| A busca perdia o teclado a cada segundo | As linhas são as mesmas | `qml_settings` (`searchKeepsTheFocus`) |
| Esvaziar a lixeira não mudava o espaço livre mostrado | Muda | `qml_settings` (`trash`) |
| "Ouvir" com o volume em 0% não tocava nem dizia por quê | Diz | `qml_settings` (`soundsOfTheSystem`) |
| **Calculadora:** `(√(2)^2)!` era "indefinido" | É 2 | `expression` |

### Desempenho

| Problema | Correção |
|---|---|
| Uma imagem grande num aviso parava o shell por 60 ms ou mais, e cada remetente novo gravava no disco | A imagem é lida à parte, e os remetentes são gravados juntos |
| O volume de "Avisos e sistema" gravava no disco a cada passo do arraste | Grava 60 ms depois do último |
| Configurações fazia 945 perguntas ao KWin em cada abertura | Uma vez, e só na página dos atalhos |
| Um relógio com segundos acordava Configurações a cada segundo, em qualquer página | Só onde a hora aparece |
| A Galeria lia inteira cada foto só selecionada, e GIFs seguiam animados escondidos | Só o que se vê |
| Um monitor que saía durante a preparação das janelas a encerrava para os outros | Segue com os que ficaram |

### O que a verificação da versão 0.1.1 encontrou

A verificação completa nas três montagens (comum, de entrega e com os sanitizers) rodou duas vezes. Cada uma teve duas falhas em cerca de 1.390 execuções, todas diferentes e uma vez só. Metade era do Orla e metade dos testes.

- **O menu da engrenagem não abriu.** Era um defeito do Orla, e raro: o registro do KWin mostrou a janela da doca do tamanho da tela. Um quadro sai no meio da mudança de borda, o KWin responde com o tamanho da borda que já não vale, e não manda outro, porque para ele a superfície já tem o tamanho certo. Com rajadas de cinco mudanças, acontecia em 7 de 1.384; depois da correção, em nenhuma de 1.928.
- **Importar na Galeria.** Era do teste: o KWin devolve uma janela ao lugar de antes quando o programa demora a responder. O Orla já cuidava disso nas janelas que ele move. O teste passou a esperar que ela fique, e não falhou mais em 48 repetições, com dez ao mesmo tempo.
- **O teclado se perdia na visão geral.** Era um defeito do Orla, e raro. Logo depois de um atalho, a janela fica alguns milissegundos sem o teclado. Se nesse instante a janela escolhida saía da visão geral, por causa da troca de área, o Orla entendia que ela não tinha o foco e não o passava para outra. A primeira seta então só o encontrava de novo, em vez de andar. Acontecia em cerca de 1 de cada 100 trocas, com catorze sessões ao mesmo tempo; depois da correção, em nenhuma de 435. A lista de avisos tinha a mesma regra e foi corrigida junto. O contorno do foco também passa para quem ocupou o lugar (`FocusKeeper.qml`), e uma janela que se fecha o esquece: cada abertura é como a primeira.
- **Uma nota gravada de novo.** Era do teste: o arquivo já estava escrito, e a nota só se dá por gravada um instante depois, em outra linha de execução. O teste passou a esperar.

## Medições

Versão de entrega, na máquina do proprietário, em sessão aninhada sem janela.

| O quê | Antes da revisão | Depois |
|---|---|---|
| Abertura do shell | 0,40 a 0,45 s | 0,38 a 0,45 s |
| Memória própria do shell na entrada | 290 MiB | 290 a 293 MiB |
| Repouso | 0,00 a 0,13 % de um processador | 0,00 a 0,13 % |
| Abertura das Configurações | Não medida | 0,33 s, e 0,0 % em repouso |

**Quadros** (`measure_frames.py`, 2560 × 1080 a 60 Hz): menu, painéis, dock, barra, janelas, troca de área e rolagem perdem de 0 a 3 quadros por movimento, e a maioria nenhum. A visão geral perde de 10 a 16 em cada 150 ao abrir depois de um repouso, como antes (SPEC 0036). A troca de tema perde 10 em 126, também como antes.

**Memória depois de muitas repetições** (`tests/shell/measure_endurance.py`): 24 voltas de menu e painéis, cerca de 530 aberturas.

- O shell vai de 250 a 259 MiB nas quatro primeiras voltas e fica ali.
- O KWin sobe uma vez, de 151 a 192 MiB, nas primeiras seis voltas, e depois varia 2 MiB nas outras dezoito. É uma reserva que ele faz, e não algo que se perde a cada abertura.
- Janelas, áreas de trabalho, volume, temas e avisos, cada um repetido sozinho: estável.

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| Colar no bloqueio | Nunca | Colar só com o olho fechado: a senha certa continuaria no que foi copiado, e quem está diante da tela saberia que há algo ali |
| Sinais do editor numa nota | Saem ao gravar | Recusar a gravação: a pessoa não os vê, e não saberia o que apagar |
| Números dos avisos | Começam pela hora | Guardar o último: uma gravação por aviso |
| Tamanho de uma janela que só foi vista maximizada | Dois terços da área, no meio | O tamanho pedido pelo programa: o KWin não o conta |

## Limitações

- O que as medições já diziam continua valendo: a visão geral perde quadros logo depois de um repouso (SPEC 0036).
- Um monitor que volta com valores errados só é corrigido enquanto o Orla está aberto.
- Os menus da barra perguntam ao KWin por cada atalho na primeira vez em que aparecem, e guardam a resposta. São no máximo seis perguntas curtas, uma só vez, e nenhuma medição mostrou atraso.
