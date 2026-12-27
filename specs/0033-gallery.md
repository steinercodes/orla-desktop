# SPEC 0033 — Galeria

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 7 (Aplicativos próprios), parte 8 de 9
- Depende de: SPECs 0014, 0022, 0025 a 0027
- ADRs relacionados: 0008, 0018

## Problema e objetivo

Uma imagem aberta em Arquivos vai hoje para um programa de fora, e o papel de parede só pode ser um dos cinco do Orla. A Galeria mostra as imagens da pessoa, e uma imagem própria passa a servir de papel de parede.

## Escopo

1. **Aplicativo Galeria** (`org.orla.Gallery`), como em `design/Galeria.dc.html`: os quatro álbuns, a grade, a importação e a vista de uma imagem, com aproximar, girar, favorita e apresentação.
2. **Imagens reais**: as da pasta Imagens e do que há dentro dela, achadas em segundo plano, mais os papéis de parede do Orla.
3. **Papel de parede próprio**, pela Galeria e pelo menu de um arquivo em Arquivos e na área de trabalho.
4. **Abrir imagens** pedidas por Arquivos ou por outro programa.

**Fora do escopo**, por não estarem no design: editar ou recortar, marcadores, mapas, vídeos, contas na internet, câmera e digitalização.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a geometria e os textos do protótipo na grade e na vista, na janela inicial, na mínima e na grande | Medição do protótipo e captura 27 | Atendido |
| R2 | Mostra as imagens da pasta Imagens e das que estão dentro dela. Uma que chega, muda ou some aparece sem reabrir a janela | Testes de unidade e QML | Atendido |
| R3 | Importar copia para Imagens, pela escolha de arquivos ou soltando na janela. Nunca escreve por cima, e recusa o que não é imagem | Testes QML e sessão | Atendido |
| R4 | Na vista: aproximar no ponto do ponteiro, mover, girar, passar de uma para outra, marcar, apresentar e mandar para a lixeira | Testes QML | Atendido |
| R5 | As favoritas continuam marcadas depois de fechar, de renomear, de mover dentro de Imagens e de voltar da lixeira | Testes de unidade | Atendido |
| R6 | Uma imagem própria vira papel de parede na área de trabalho, na visão geral e no bloqueio, e continua lá se o original sumir | Testes de unidade e sessão | Atendido |
| R7 | Imagem danificada, cortada, enorme ou disfarçada não derruba nada nem ocupa memória sem limite. A janela diz que não pôde abrir | Testes de unidade com arquivos feitos para isso | Atendido |
| R8 | Aberta por Arquivos ou por outro programa, mostra a imagem pedida e passa pelas outras da mesma pasta | Testes QML e sessão | Atendido |
| R9 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste, sem movimento e economia | Testes QML | Atendido |
| R10 | Dez mil imagens não travam a janela, e a memória não cresce com o uso | Medição | Atendido |
| R11 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quais imagens | A pasta Imagens e as pastas dentro dela, sem as ocultas e sem seguir atalhos para pastas | É onde a pessoa guarda imagens. Procurar na pasta pessoal inteira misturaria ícones e arquivos de programas |
| "Papéis de parede" | Os cinco do Orla, de dia e à noite, como no protótipo. Não vão para a lixeira nem aparecem numa pasta | São do sistema |
| "Importadas" | Todas as imagens da pessoa | É o que o protótipo conta |
| Importar | Copia. Um nome repetido ganha um número, sem perguntar | O original fica onde está, e nada se perde |
| Favoritas | Uma lista em `~/.local/share/orla`, com o caminho e a identidade do arquivo | Renomear em Arquivos não pode apagar a marca, e o arquivo da pessoa não muda |
| Girar | Só na vista, como no protótipo. O arquivo não muda | Gravar uma foto girada perderia qualidade ou metadados. A orientação que a câmera registrou é respeitada |
| Uma imagem girada | Cabe na janela | No protótipo ela sai pelas bordas |
| Mover uma imagem aproximada | Até a borda dela | No protótipo ela pode sumir da tela |
| Papel de parede próprio | Uma cópia em JPEG, do tamanho das telas, em `~/.local/share/orla/wallpapers`. A cópia sem uso é apagada | O shell e o bloqueio nunca abrem o arquivo original, que é entrada não confiável, e o papel não some com ele |
| Um papel para cada área | A imagem vai para a área em uso | É a mesma regra de Configurações |
| Formatos | Uma lista fechada: JPEG, PNG, GIF, SVG, BMP, AVIF, HEIF, JPEG XL e ícones. O conteúdo decide, não o nome | Os outros leitores instalados chamam programas de fora ou são pouco mantidos |
| Várias imagens de uma vez | A vista passa só por elas | Foi o que a pessoa escolheu |
| Apresentação | A tela não apaga nem bloqueia enquanto dura | A pessoa está olhando sem tocar em nada |
| O que some na janela estreita | Girar, apresentar e papel de parede ficam no menu do clique direito | No protótipo não há outro caminho |

## Projeto

| Parte | O que faz |
|---|---|
| `src/files/picture_file`, `thumbnails` | Dizem o que é uma imagem e a leem no tamanho pedido, com os limites |
| `src/files/own_wallpapers` | Faz, acha e limpa as cópias que servem de papel de parede |
| `src/app/awake_request` | Pede para a tela ficar acesa. A Mídia também vai usar |
| `src/files/folder_search` | Procura as imagens de uma pasta em segundo plano e acompanha as mudanças |
| `apps/gallery/favorites` | As marcas |
| `apps/gallery/pictures`, `picture_list` | Os álbuns, a contagem e as listas |
| `apps/gallery/qml` | A janela |

## Segurança e privacidade

- Toda imagem é entrada não confiável: tamanho do arquivo, pontos e memória têm limite, e a leitura fica fora da interface.
- O formato é conferido antes, e só o leitor daquele formato é chamado. Isso vale também para as miniaturas de Arquivos e da área de trabalho.
- Um nome de papel de parede nas preferências só pode ser um dos cinco ou uma cópia feita pelo Orla: nunca um caminho.
- Nomes e caminhos não vão para os registros.

## Plano de testes

1. Unidade: procura em pastas com atalhos, ocultas e sem permissão; favoritas renomeadas, movidas e repetidas; leitura de arquivos danificados e disfarçados; cópias do papel de parede.
2. QML: a grade e a vista por teclado, ponteiro e toque; comparação com o protótipo.
3. Sessão aninhada: abrir por Arquivos, importar, usar como papel de parede e ver o resultado na área de trabalho e na visão geral.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. As imagens da pessoa não mudam. Um papel de parede próprio volta a ser o do Orla.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Fidelidade (R1)

Treze estados medidos no protótipo e comparados na janela do Orla: grade, álbuns, nenhuma imagem, vista, vista estreita e larga, com aproximação e com giro. Lugar e tamanho com até 1 px de diferença. Comparada lado a lado com a captura 27, no claro e no escuro.

### Na sessão inteira (R3, R6 e R8)

Com `python3 tests/shell/test_gallery.py`, numa pasta pessoal de teste:

- Um clique duplo em Arquivos abre a imagem na Galeria, com as outras da pasta. Outra imagem usa a mesma janela. "Mostrar na pasta" volta para Arquivos.
- Importar pela escolha de arquivos e soltando uma imagem que veio de Arquivos. Os originais continuam no lugar.
- Papel de parede próprio na área de trabalho, na visão geral, em cada área e na tela de bloqueio, esta com autenticação inventada. Ele continua depois de apagar o original e de derrubar o shell.

### Medições (R10)

Versão de entrega, na RTX 4060 Ti, janela inicial em 1440 × 900:

| Situação | Resultado |
|---|---|
| Abrir, com 20 imagens | 0,35 s (0,34 a 0,44) |
| Memória própria, com 20 imagens | 102 MiB; 104 depois de usar |
| Parada | 0,0% de um núcleo |
| Abrir, com 10 mil imagens | 0,40 s |
| Percorrer 10 mil imagens, cinco vezes | De 147 a 157 MiB, sem crescer |
| Uma página já vista antes | 88 ms de processador |
| Uma página nova, com nove miniaturas a fazer | 0,37 s de processador, fora da interface |
| Ir de uma ponta à outra | 0,13 s de processador |
| Passar para a próxima na vista | Cerca de 75 ms de processador |

### Diferenças em relação ao protótipo

- **"Ajustar à janela"** tem 34 px de altura, e não 18, para ser fácil de acertar.
- **Textos discretos sobre o vidro** usam uma cor com mais contraste.
- **Nomes longos** terminam em reticências. No protótipo, passam por cima dos botões.
- **Menu do clique direito** na grade e na vista. O protótipo não o tem.
- **Contorno na grade** enquanto se arrasta uma imagem de fora, e o andamento de uma importação demorada.

### Problemas que os testes acharam

1. "Mover para a lixeira" na vista podia apagar a imagem seguinte: a tela já havia passado para ela. Agora cada comando recebe o endereço da imagem em que foi pedido. O mesmo vale para o menu aberto durante uma apresentação.
2. As imagens roladas passavam por cima do cabeçalho da grade. Corrigido.
3. A faixa de miniaturas, mesmo escondida, lia centenas de imagens ao ir ao fim da lista. "End" gastava 3 s de processador e agora gasta 0,13 s.
4. A leitura de fotos grandes deixava até 80 MiB presos no processo. Agora voltam ao sistema.
5. Abrir uma segunda imagem da mesma pasta deixava a lista carregando para sempre. Corrigido.
6. Um passo manual ligava o relógio da apresentação. Corrigido.
7. Em Arquivos e na escolha de arquivos, a primeira letra digitada pulava o primeiro nome. Corrigido.
8. Um teste novo criou uma pasta vazia em `~/.local/share`, já removida. Agora todos os testes recebem pastas próprias, mesmo que esqueçam de pedir.
9. Uma miniatura podia derrubar o programa que a mostrava, ou nunca aparecer (2026-12-26). A mesma peça lia a imagem numa thread e avisava o Qt Quick, que podia apagá-la em outra no meio do aviso. Quando a leitura era rápida demais, o aviso saía antes de alguém ouvir. Agora quem lê e quem responde são peças separadas, em `src/pictures`, também para as imagens dos avisos. O teste `answersEndInAnotherThread` pede 50 mil imagens; com o código antigo, parava antes de mil.

### Limitações

- WebP e TIFF dependem do pacote opcional `qt6-imageformats`, que não está neste computador. Com ele, abrem na Galeria, como a máquina virtual mostrou (SPEC 0037). Ela é oferecida para os dois tipos, mas não é a escolha padrão: sem o pacote, não abriria.
- O papel de parede próprio não foi visto num bloqueio real, que depende de autorização.
- "A tela não apaga" foi testado com o serviço inventado, porque a janela aninhada não tem bloqueio.
- O leitor de tela Orca foi usado nas Configurações, no menu, no painel rápido e nas Notas (SPEC 0037). Aqui, só a árvore de acessibilidade foi conferida.
