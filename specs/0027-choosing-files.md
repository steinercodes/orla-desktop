# SPEC 0027 — Escolha de arquivos, "mostrar na pasta" e ajustes

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 7 (Aplicativos próprios), parte 2 de 9, segunda metade
- Depende de: SPECs 0014, 0023, 0025 e 0026
- ADRs relacionados: 0016 e 0018

## Problema e objetivo

Um programa que pede um arquivo ainda recebe a janela do GTK. "Mostrar na pasta", no navegador, abre o gerenciador de outro ambiente. E Configurações ainda não tem as linhas de arquivos nem a seção "Cópia e versões" do protótipo. Esta parte fecha o assunto dos arquivos.

## Escopo

1. **Escolha de arquivos dos portais**: abrir um ou vários, escolher uma pasta, salvar um e salvar vários.
2. **"Mostrar na pasta"** pedido por outros programas, pelo nome que todos usam (`org.freedesktop.FileManager1`).
3. **Configurações**:
   - "Arquivos", na seção "Arquivos e privacidade", e "Abrir com um clique" também em "Acessibilidade";
   - "Lixeira", em "Armazenamento";
   - "Cópia e versões": guardar e trazer de volta as preferências, versão e restaurar.

**Fora do escopo**

- "Avisos guardados", que chega com o aplicativo Avisos. "Favoritos do Navegador" não se aplica.
- "Voltar ao estado original", que apaga os arquivos da pessoa. Veja "Decisões".
- Procurar e instalar atualizações. O Orla é um pacote do sistema.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Um programa que usa o portal abre a escolha do Orla, com as mesmas peças de Arquivos, por cima da janela dele | Cliente do portal e um programa real, na sessão aninhada | Atendido |
| R2 | Abrir: um, vários ou uma pasta. Só o que o programa aceita pode ser escolhido, e o filtro muda isso | Testes de serviço, QML e do portal | Atendido |
| R3 | Salvar: nome e pasta sugeridos, nome inválido recusado, pasta sem permissão avisada e substituição sempre perguntada | Testes QML e do portal | Atendido |
| R4 | Salvar vários numa pasta nunca escreve por cima de nada: um nome que já existe ganha um número | Teste do portal | Atendido |
| R5 | Opções extras do programa, como codificação, aparecem e voltam com a resposta | Teste do portal | Atendido |
| R6 | Desistir, fechar a janela ou o programa pedinte sumir encerra a escolha, sem resposta falsa | Teste do portal | Atendido |
| R7 | Pedido malformado, enorme ou com caminho estranho não trava o portal nem mostra texto do programa como se fosse do Orla | Testes de limites | Atendido |
| R8 | "Mostrar na pasta" abre Arquivos com o item marcado; propriedades abrem as propriedades. Só enquanto o Orla é a sessão | Teste na sessão aninhada | Atendido |
| R9 | As linhas de Configurações reproduzem o protótipo e mudam o que dizem | Medição e testes QML | Atendido |
| R10 | Uma cópia das preferências volta igual. Um arquivo que não é do Orla, incompleto ou com valores impossíveis não estraga nada | Testes de serviço | Atendido |
| R11 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste e sem movimento | Testes QML | Atendido |
| R12 | `tools/check.sh` completo; computador e pasta pessoal do proprietário inalterados | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Desenho da escolha | A janela de Arquivos sem o painel de informações, com um rodapé de escolha: nome, filtro, "Cancelar" e a confirmação | O protótipo não tem essa tela. Todas as peças são as já aprovadas |
| Quem desenha | O `orla-portal`, com a biblioteca de Arquivos | É ele que responde ao serviço central. Só carrega essas peças quando alguém pede |
| Janela comum | Com moldura, por cima da janela que pediu, e que pode ser movida | Muitas vezes é preciso ler o que está atrás para decidir |
| De quem é a janela | Na doca e na barra, do aplicativo que pediu | Para a pessoa, ela é parte daquele aplicativo |
| Pastas e arquivos juntos | Ao escolher vários arquivos, as pastas saem da seleção | Uma resposta não pode ter os dois, e `Ctrl + A` deixaria "Abrir" desligado |
| Mais de uma escolha | Uma janela para cada pedido, até o limite de três por aplicativo | O mesmo limite dos consentimentos |
| O que se pode fazer nela | Navegar, procurar, ordenar, criar pasta e renomear. Não copia, move nem exclui | Quem escolhe um arquivo não espera mudar os outros |
| Nome do programa | Aparece no título, dado pelo serviço central. O título que o programa manda vem depois | Um programa não pode se passar pelo Orla |
| Última pasta | Lembrada para cada programa, na pasta de estado | O costume de todos os ambientes |
| Onde o pedido começa | A pasta sugerida pelo programa, a última dele ou Documentos | Nesta ordem |
| Teclas logo que a janela aparece | A resposta só vale depois de 0,6 s. Ao abrir, cada tecla recomeça essa espera; ao salvar, a pessoa já pode escrever o nome. `Esc` vale desde o início | A pessoa podia estar escrevendo no aplicativo, e um `Enter` entregaria um arquivo ou a pasta inteira |
| "Mostrar na pasta" | O shell atende o nome enquanto o Orla é a sessão, e passa o pedido ao gerenciador padrão | O arquivo que ativa esse nome já pertence ao Nautilus. Instalar outro criaria conflito entre pacotes |
| Cópia das preferências | Um arquivo `.json` em Documentos, como no protótipo, sem senhas, permissões, histórico, posições nem contas | A pessoa pode guardar o arquivo em qualquer lugar |
| O que não entra na cópia | A conta, os aplicativos padrão, as ligações de rede e quais aplicativos já mandaram avisos | São deste computador ou desta conta, ou são de outros programas |
| Pergunta antes de trazer de volta | Sim, como em "Restaurar" | Ela troca tudo o que a pessoa ajustou desde então |
| "Cópia guardada" | Uma mensagem na janela, em vez de um aviso | A pessoa está olhando para ela |
| "Novidades" de cada versão | Não aparecem | As do protótipo contam a história de um produto fictício |
| Trazer de volta | Pela escolha de arquivos do Orla | O protótipo mostra uma lista de todos os `.json`. Procurar no disco inteiro seria lento |
| Valores de outra versão | O que o Orla conhece e aceita entra; o resto é ignorado, e a pessoa sabe quantos | O protótipo faz o mesmo, sem contar |
| "Voltar ao estado original" | Não existe | Apagaria os arquivos de verdade. "Restaurar só as preferências" faz o que é do Orla |
| "Atualizações" | Diz a versão e que elas vêm com as do sistema | Uma procura simulada seria falsa |

## Projeto

| Parte | O que faz |
|---|---|
| `src/portal/file_chooser_portal` | Os três pedidos, com limites, e as respostas |
| `src/files/file_filter` | O que um programa aceita: nomes e tipos |
| `src/files/file_choice` | O estado de uma escolha: modo, filtro, nome e se pode confirmar |
| `apps/files/qml/ChooserWindow` | A janela, com as peças de Arquivos |
| `src/shell/folder_shower` | `org.freedesktop.FileManager1` |
| `apps/settings/preference_copy` | Guardar, conferir e trazer de volta |
| `apps/settings/qml/BackupSection` | A seção |

## Segurança e privacidade

- Textos do programa aparecem sem formatação e com tamanho limitado. Filtros, opções e nomes têm limite de quantidade.
- A resposta só tem o que a pessoa escolheu. Desistir não diz nada sobre as pastas.
- Um atalho escolhido é resolvido pelo serviço central, que só entrega ao aplicativo isolado aquele arquivo.
- A cópia das preferências é um arquivo comum, só com leitura e escrita da pessoa. Trazer de volta passa pelas mesmas verificações de um valor escrito à mão e nunca executa nada.

## Plano de testes

1. Unidade: filtros, nomes, estado da escolha, pedidos ruins e cópia das preferências.
2. QML: a janela inteira, por teclado e com o ponteiro, e as seções.
3. Integração na sessão aninhada: cliente isolado, um programa GTK, um Qt e o Firefox à mão.
4. "Mostrar na pasta" com um cliente do barramento.
5. Verificação completa e comparação do computador.

Nenhum teste toca a pasta pessoal ou a lixeira do proprietário.

## Reversão

Reverter o commit e recompilar. Em `orla-portals.conf`, a linha `org.freedesktop.impl.portal.FileChooser=gtk` devolve a janela do GTK.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

**Memória do portal**, contada com a parte dividida com outros programas: 94 MB parado, 212 MB com a janela de escolha aberta, 204 MB depois de fechá-la, 207 MB depois de 30 escolhas e 209 MB depois de 60. A janela fica pronta para a próxima vez, e o uso repetido quase não acrescenta.

**Com programas de verdade**, na sessão aninhada: um cliente isolado, um programa GTK 4 e um Qt 6 pediram arquivos pelo portal. As janelas ficaram por cima da janela de cada um, e o que foi escolhido chegou a eles. O cliente isolado só alcançou o arquivo escolhido. Na sessão instalada, outro programa pediu "mostrar na pasta" e quem respondeu foi Arquivos, com o Nautilus instalado no computador.

**Diferenças do protótipo**

- As decisões acima: não há lista de todos os `.json`, "Novidades" nem "Voltar ao estado original".
- "Favoritos do Navegador" e "Avisos guardados" não aparecem em "Limpar". O segundo chega com o aplicativo Avisos.

**Problemas que os testes acharam**

- A cópia das preferências guardava valores antigos quando outra parte do Orla tinha acabado de mudá-los, e "Restaurar" não mudava esses valores.
- `Ctrl + A` numa escolha de vários arquivos marcava também as pastas e desligava "Abrir".
- A janela de escolha aparecia na doca como outro aplicativo, sem ícone, e a barra dizia "orla-portal".
- Um nome de aplicativo muito comprido passava por baixo do relógio da barra. Agora ele é cortado antes.
- Na largura prevista no início, o endereço e a busca ficavam espremidos. A janela tem agora o tamanho inicial de Arquivos.

## Limitações

- Um programa que não foi aberto pelo Orla e não se identifica aparece como "Um aplicativo não identificado". É o caso dos que são abertos por um terminal.
- O programa decide se usa o portal. Alguns, como os GTK 3 fora de um pacote isolado, abrem a janela deles.
- O aplicativo pode sugerir a pasta e o nome, como em outros ambientes. A pessoa vê os dois antes de confirmar.
- "Mostrar na pasta" abre no máximo cinco pastas de uma vez.
- O Firefox e um Flatpak instalado de verdade abriram e salvaram por esta janela na máquina virtual (SPEC 0037). Ela mostrou que, com "Todos os arquivos" escolhido, uma pasta vazia dizia "Nada deste tipo aqui". Corrigido (`file_choice`, `qml_chooser`).
