# SPEC 0034 — Mídia

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 7 (Aplicativos próprios), parte 9 de 9
- Depende de: SPECs 0014, 0016, 0018, 0022, 0025, 0026 e 0033
- ADRs relacionados: 0008, 0010, 0018

## Problema e objetivo

Uma música aberta em Arquivos vai hoje para um programa de fora. O painel rápido e o bloqueio já comandam qualquer tocador que siga o padrão MPRIS, mas o Orla ainda não tem o seu, nem o widget de mídia do design.

## Escopo

1. **Aplicativo Mídia** (`org.orla.Player`), como em `design/Midia.dc.html`: a lista de músicas e vídeos, as ondas que seguem a música, o vídeo, os botões, a posição e o volume.
2. **Arquivos reais**: os das pastas Música e Vídeos e do que há dentro delas, com título, autor e duração lidos do próprio arquivo.
3. **MPRIS**, para o painel rápido, o bloqueio, o widget e outros programas.
4. **Widget de mídia** na área de trabalho, com a preferência em Configurações.
5. **Teclas de mídia** do teclado, para qualquer tocador.
6. **Pausa quando o fone sai**, também para qualquer tocador.

**Fora do escopo**, por não estarem no design: capas, letras, legendas, listas de reprodução salvas, rádio e serviços na internet, CDs, edição de etiquetas, equalizador do próprio aplicativo (o do Orla fica em Configurações, Som) e velocidade.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a geometria e os textos do protótipo com música, com vídeo, tocando, carregando e sem nada, na janela inicial, na média, na mínima e na grande | Medição do protótipo e captura 28 | Atendido |
| R2 | A lista mostra os áudios e vídeos das duas pastas. Um que chega, muda ou some aparece sem reabrir a janela | Testes de unidade e QML | Atendido |
| R3 | Tocar, pausar, ir a uma posição, próxima, anterior, ordem aleatória e repetir funcionam com arquivos reais, por ponteiro, teclado e MPRIS | Testes de unidade, QML e sessão | Atendido |
| R4 | As ondas seguem o que está tocando, param com a pausa, e ficam paradas sem movimento e em economia | Testes de unidade e QML | Atendido |
| R5 | O vídeo aparece inteiro, na proporção dele, também em tela cheia, e a tela não apaga enquanto ele toca | Testes QML e sessão | Atendido |
| R6 | A música continua com a janela fechada. O painel rápido, o widget e o bloqueio mostram e comandam o que toca, e trazem a janela de volta | Sessão | Atendido |
| R7 | O widget aparece só quando há uma música carregada, e pode ser desligado | Testes de sessão e das Configurações | Atendido |
| R8 | Arquivo danificado, cortado, disfarçado ou que aponta para a internet não derruba nada, não abre conexão, e a janela diz que não pôde tocar | Testes com arquivos feitos para isso | Atendido |
| R9 | Aberta por Arquivos ou por outro programa, toca o pedido. Todo tipo do desktop entry abre e toca de verdade | Testes de unidade e sessão | Atendido |
| R10 | O som segue a saída escolhida no Orla. Quando o fone em uso sai, a música pausa | Testes com servidor de som próprio | Atendido |
| R11 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste, sem movimento e economia | Testes QML | Atendido |
| R12 | Dez mil músicas não travam a janela, e a memória não cresce com o uso | Medição | Atendido |
| R13 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quais arquivos | Os de áudio e vídeo das pastas Música e Vídeos e do que há dentro delas, sem os ocultos e sem seguir atalhos para pastas | É onde a pessoa os guarda, como na Galeria |
| Um arquivo de outro lugar | Entra na lista enquanto o aplicativo estiver aberto | A lista precisa mostrar o que toca |
| Título e autor | Os do próprio arquivo. Sem eles, o nome do arquivo sem a extensão, e nenhum autor | No protótipo os nomes já vêm prontos |
| Ordem | Áudios e depois vídeos, pelo título | É a do protótipo |
| Fila | A lista inteira. Quando a pessoa abre vários arquivos juntos, só eles, na ordem em que vieram | Foi o que a pessoa escolheu |
| Fim da música | Passa para a próxima, e para na última | É o que o protótipo faz |
| Ordem aleatória | Toca todas uma vez antes de repetir alguma, e "Anterior" volta à que tocou antes | No protótipo é um sorteio a cada vez, que repete e não volta |
| Repetir | A mesma música | É o que o protótipo faz |
| Volume | O do computador, como no protótipo. O do aplicativo fica no painel rápido, em "Volume por aplicativo" | Um lugar para cada um |
| Cores das ondas | As quatro do protótipo. Cada música tem sempre a mesma, escolhida pelo título | No protótipo cada música tem a sua |
| Vídeo com outra proporção | Inteiro, com o fundo do palco nas sobras | Cortar esconderia parte da imagem |
| Tela cheia | `F`, `F11` ou o menu do clique direito, `Esc` para sair. A barra de baixo aparece ao mover o ponteiro | O design não prevê, e ver um filme sem ela não serve. Nada muda no desenho da janela |
| Fechar a janela | A música continua. Um vídeo para | No protótipo a música não depende da janela, e o widget e o painel a comandam. O programa se encerra sozinho 15 minutos depois de uma pausa sem janela |
| Tela acesa | Só com vídeo | `docs/qualidade-e-seguranca.md`: música não impede o bloqueio |
| Importar | "Importar áudio" copia para Música. Soltar na janela aceita também vídeos, que vão para Vídeos. Nunca escreve por cima | Como na Galeria |
| Decodificação | Qt Multimedia com FFmpeg, já instalados. Vídeo pela placa, pedindo só a tecnologia da placa que existe | Procurar todas segurou a janela por 3,5 s neste computador |
| Internet | Nenhuma: só arquivos do computador, e o decodificador só pode abrir arquivos | Uma lista disfarçada de vídeo poderia fazer o computador buscar um endereço |
| Listas de reprodução (`.m3u`) | Não abrem | O design não tem, e elas apontam para endereços |
| Etiquetas | TagLib, em segundo plano, com textos limitados a uma linha de 300 letras | Biblioteca mantida; o arquivo é entrada não confiável |
| MPRIS sem endereço do arquivo | Título, autor e duração, sem o caminho | Qualquer programa da sessão lê o que está ali |
| Quando o widget aparece | Com uma música carregada, também antes de tocar | É o que a captura 28 mostra |
| "Próxima" depois de uma pausa | Toca | É o que o protótipo faz, na janela e no widget |
| Som numa pausa | Depois de 5 segundos, o tocador solta a placa de som. Ao voltar, a música segue do mesmo ponto | A biblioteca continuava mandando silêncio, o que gastava 2% de um núcleo e não deixava a placa dormir |
| Teclas do teclado | Tocar ou pausar, pausar, parar, próxima e anterior, sempre no tocador que o painel mostra. A que só pausa nunca começa a tocar | São teclas próprias, sem outro uso |
| Fone que sai | O shell pausa o tocador | O protótipo faz isso. Vale também para navegadores e outros tocadores |
| Encaixar na doca e nos favoritos | Mídia entra nos dois, nos lugares do design | Era o último aplicativo que faltava |

## Projeto

| Parte | O que faz |
|---|---|
| `src/files/folder_search` | A procura em segundo plano que a Galeria já tinha, agora para os dois aplicativos |
| `apps/player/track`, `track_reader` | O que se sabe de um arquivo, lido fora da interface |
| `apps/player/library` | As músicas e os vídeos, em ordem, para a lista |
| `apps/player/play_order` | A fila: próxima, anterior, aleatória e repetir. Sem som, para ser testada sozinha |
| `apps/player/player` | Toca um arquivo por vez, com o Qt Multimedia, e segue a saída de som |
| `apps/player/spectrum` | Quanto há de cada faixa de som agora, para as ondas |
| `apps/player/mpris` | O tocador para os outros programas |
| `apps/player/qml` | A janela, e as ondas num shader |
| `src/shell/qml/MediaContent.qml` | O widget |
| `src/services/media` | Quem toca agora, com os comandos do widget, do painel, do bloqueio e das teclas |
| `src/services/sound` | Avisa quando a saída portátil em uso vai embora, e dá a cada programa o nome do aplicativo instalado |

## Segurança e privacidade

- Todo arquivo é entrada não confiável. Só caminhos do computador são aceitos, o tipo é conferido pelo conteúdo, e listas de reprodução são recusadas.
- O decodificador só tem permissão para o protocolo de arquivos. Um teste abre um arquivo que aponta para um servidor local e confere que nada chega a ele.
- As etiquetas são lidas por uma biblioteca mantida, fora da interface, e os textos são cortados e postos numa linha.
- Nomes e caminhos não vão para os registros nem para o barramento.

## Plano de testes

1. Unidade: a fila com ordem aleatória e repetição, as faixas de som com tons conhecidos, a leitura de etiquetas em arquivos bons e danificados, a biblioteca com mudanças, e o MPRIS num barramento próprio.
2. QML: a janela por teclado e ponteiro, com arquivos reais curtos feitos na hora, e a comparação com o protótipo.
3. Sessão aninhada, com servidor de som próprio: abrir por Arquivos, tocar com a janela fechada, comandar pelo painel, pelo widget e pelas teclas, trocar de saída e tirar o fone.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. Nenhum arquivo da pessoa muda.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Fidelidade

Janela e widget comparados com o protótipo e com a captura 28 em 1440 × 900. Geometria e textos a menos de 1 px nos estados de repouso, tocando, carregando, vídeo, nada tocando e nome longo, e nas janelas inicial, média, mínima e grande.

### Medições

Versão de entrega, na RTX 4060 Ti, janela inicial em 1440 × 900. Porcentagem de um núcleo, com `measure_apps.py` e `measure_player.py`:

| Situação | Resultado |
|---|---|
| Abrir | 0,33 s (0,31 a 0,40) |
| Abrir, com 10 mil músicas | 0,36 s (0,35 a 0,44), com a lista pronta em 0,42 s |
| Parada, sem tocar | 0,0%, 61 MiB próprios |
| Tocando, com as ondas à vista | 11%, 133 MiB |
| Tocando, minimizada | 4% |
| Tocando, sem janela | 2%, 72 MiB |
| Em pausa | 0,0% |
| Vídeo em 1920 × 1080, 60 quadros por segundo | 16%, 347 MiB |
| Vídeo em 3840 × 2160, 60 quadros por segundo | 30%, 542 MiB |
| Depois de 40, 80, 120, 160 e 200 músicas | 209, 110, 129, 213 e 142 MiB: varia, sem crescer |

### Diferenças em relação ao protótipo

- **Tela cheia, menu do clique direito e soltar arquivos na janela**: o protótipo não os tem.
- **Teclas na posição**: as setas andam 5 segundos por vez.
- **Botões e volume sem uso** ficam apagados quando não há música, outra faixa ou som no computador.

### Problemas que os testes acharam

1. A janela levava 1,2 s para abrir: a biblioteca de vídeo experimentava todos os decodificadores da placa. Agora ela só entra quando algo vai tocar, e só procura o decodificador da placa em uso.
2. Em pausa, o programa continuava ligado à placa de som. Corrigido.
3. O painel de som mostrava "Player" no lugar de "Mídia". Programas que falam direto com o PipeWire agora aparecem com o nome e o ícone do aplicativo instalado, no painel e em Configurações.
4. Arquivos Opus eram recusados, vídeos sumiam dentro do palco com cantos arredondados e a barra da tela cheia não se escondia. Corrigidos.
5. Uma amostra de som inválida travaria as ondas, e uma posição negativa pedida por outro programa era aceita. Corrigidos.
6. A visão geral podia abrir com o teclado na janela errada, ou no monitor errado, logo depois de uma troca de janela. Corrigido.
7. Dois arquivos novos do shell ficaram fora do módulo, e o shell não abria. A verificação agora aponta isso, e a análise de C++ passou a cobrir oito pastas de testes que faltavam.

### Limitações

- As teclas de mídia foram testadas com um teclado simulado, e o fone com uma saída simulada. Um fone de verdade depende do teste na máquina.
- A decodificação pela placa foi exercida só na NVIDIA deste computador.
- "A tela não apaga" foi testado com um bloqueio inventado, porque a janela aninhada não tem bloqueio.
- O leitor de tela Orca foi usado nas Configurações, no menu, no painel rápido e nas Notas (SPEC 0037). Aqui, só a árvore de acessibilidade foi conferida.
