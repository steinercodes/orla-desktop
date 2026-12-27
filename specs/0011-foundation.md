# SPEC 0011 — Base do Orla: construção, tokens, fontes e controles comuns

- Estado: aprovada pelo usuário em 2026-12-22, com as decisões 1A e 2A; validada pelo usuário em 2026-12-22
- Data: 2026-12-22
- Etapa do roteiro: 2 (Foundation)
- ADRs relacionados: [ADR 0005](../docs/adr/0005-foundation.md)

## Problema e objetivo

As provas da Etapa 1 são descartáveis: cada uma tem o próprio projeto, os próprios botões e as próprias medidas. A partir daqui começa o código do produto.

O objetivo é ter um módulo `Orla` que todos os programas usem, com cores, medidas, fontes, ícones e controles iguais aos do protótipo, e testes que impeçam o código de se afastar dele.

## Escopo

**Parte A, base**

1. Projeto CMake na raiz, com configurações de desenvolvimento, entrega e sanitizers, e um só comando para construir, formatar, analisar e testar.
2. `Theme` conferido contra o protótipo e corrigido.
3. Fontes nativas, texto no tamanho exato, símbolos e ícones de aplicativos.
4. Preferências de aparência salvas e compartilhadas entre programas.
5. Tradução em arquivo separado.

**Parte B, controles**

Os da tabela "Controles comuns" de `docs/mapa-do-design.md`: botão, botão de ícone, campo de texto e de busca, interruptor, controle deslizante, escolha em segmentos, item lateral, folha de conteúdo e grupo de ajustes. Mais uma galeria, programa de desenvolvimento que mostra todos em todos os estados.

**Fora do escopo**

- Barra, dock, lançador, menus, diálogos e vidro do compositor (Etapa 3).
- Equalizador (Etapa 5, com o som).
- Tela de Configurações, cursor grande e decoração de janelas (Etapa 4).
- Instalação no sistema e pacotes (Etapa 8).

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Constrói sem avisos nas três configurações. Um comando executa tudo e falha se qualquer verificação falhar | Execução, e uma falha proposital de cada tipo | Atendido |
| R2 | Cada cor, medida, sombra e duração de `Theme` é igual à do protótipo, nos temas claro e escuro, em alto contraste, nos seis destaques e na cor personalizada | Teste que lê o CSS e o JS congelados. Exceções só de uma lista escrita e justificada | Atendido |
| R3 | O texto sobre a cor de destaque tem a cor certa nas 12 combinações | Teste escrito antes da correção | Atendido |
| R4 | Onest e JetBrains Mono carregam do próprio Orla, sem instalar no sistema, com todos os pesos usados | Larguras iguais às dos arquivos do protótipo; licença e origem registradas | Atendido |
| R5 | Textos de 11,5, 12,5 e 13,5 px têm o tamanho exato, inclusive cortados com reticências, em várias linhas e em campos | Até 0,5 px de diferença para o Firefox, com texto a 85, 100 e 135% | Atendido |
| R6 | Os 19 ícones SVG aparecem como no navegador. Símbolos e contornos ficam nítidos em 100, 125, 150 e 200% | Comparação de imagens | Atendido |
| R7 | Os nove controles reproduzem o protótipo em repouso, com mouse em cima, pressionado, com foco, selecionado, desligado e, no campo, com erro | Comparação com os controles do protótipo no Firefox, claro e escuro: posição e tamanho até 1 px | Atendido |
| R8 | Tudo funciona só com teclado, com foco visível e nome, função e estado para leitores de tela. Área de clique de pelo menos 24 px | Testes por controle | Atendido |
| R9 | Texto com contraste mínimo de 4,5:1, e ícones que informam algo com 3:1, nos dois temas e seis destaques. Em alto contraste, contornos de controles também com 3:1 | Cálculo sobre as cores resultantes | Atendido |
| R10 | Alto contraste, movimento reduzido, economia e texto a 85, 100 e 135% funcionam sem cortar conteúdo | Testes e capturas | Atendido |
| R11 | Uma preferência salva aparece em outro programa do Orla já aberto. Arquivo corrompido ou valor inválido volta ao padrão, sem impedir a abertura. Configurações do KDE e do GNOME não mudam | Dois processos em barramento próprio; arquivos defeituosos | Atendido |
| R12 | Interface em português, com a tradução em arquivo separado. Texto sem tradução faz a verificação falhar | Teste | Atendido |
| R13 | A galeria abre no KWin aninhado em 1280 × 800, 1440 × 900 e 2560 × 1080 | Capturas e demonstração | Atendido |
| R14 | As provas 0001 a 0010 continuam passando. Sem resíduos e com o GNOME intacto | Repetição completa e comparação da máquina | Atendido |

## O que já foi medido

Somente leitura e rascunhos fora do repositório:

1. **`Theme.onAccent` é sempre preto.** O QML trata nomes começados por `on` como resposta a um sinal. A propriedade precisa mudar de nome. Duas provas a usam e serão ajustadas.
2. **O Qt arredonda o tamanho das letras.** "Configurações do Orla, 13:45" em 13,5 px ocupa 187,75 px, contra 181,16 px sem arredondar, 4% a mais. Desenhar com o dobro do tamanho e reduzir à metade dá a largura exata; ao lado do Firefox, as linhas terminam no mesmo ponto.
3. **Fontes.** Os arquivos oficiais do repositório do Google Fonts têm as mesmas versões do protótipo (Onest 2.001 e JetBrains Mono 2.211) e larguras idênticas nos cinco pesos testados.
4. **Ícones.** Dos 19 SVGs, 14 usam um recorte que o Qt ignora nas duas formas que ele tem de desenhar SVG. As ondas vazam para fora do canto arredondado.
5. **Contraste.** Quase tudo passa. Ficam abaixo de 4,5:1, no tema claro, o texto mais apagado sobre os painéis (3,8 a 4,1), o texto na cor de destaque sobre fundo selecionado (3,6 a 4,5), o destaque Coral direto sobre a moldura (4,4) e o vermelho de perigo sobre um painel com o mouse em cima (4,2). No escuro, só o texto apagado sobre um item com o mouse em cima (4,0).
6. **Alto contraste escuro.** O CSS herda o preenchimento do tema claro, que quase some (1,05:1). `Theme` já usa o do tema escuro. Fica como exceção registrada em R2.

## Arquitetura

```
CMakeLists.txt, CMakePresets.json
qml/Orla/          Theme, Icon, IconPaths, controles, fontes e ícones derivados (módulo Orla)
src/settings/      preferências de aparência
resources/         tradução
examples/gallery/  galeria de desenvolvimento
tests/unit, tests/qml, tests/visual
tools/check.sh     todas as verificações
```

- **`Theme` continua em QML**, onde `CLAUDE.md` o coloca, e as provas seguem usando o mesmo arquivo. A fonte única dos valores é o CSS congelado; o teste de R2 compara. A decoração, que é C++ dentro do KWin, usará o mesmo teste na Etapa 4.
- **Controles** sobre `QtQuick.Templates`, que traz comportamento, teclado e acessibilidade sem aparência. Nada de Kirigami ou Breeze.
- **Preferências** com KConfig Core, em arquivo próprio (`orlarc`), sem herdar `kdeglobals`. A biblioteca já está instalada (6.33), grava de forma atômica e avisa outros processos. Licença LGPL, compatível com ligação dinâmica.
- **Tradução:** textos-fonte em inglês e português no arquivo de tradução, como pede `CLAUDE.md`. Os textos em português que estão em `Theme` passam para lá.
- **Ícones:** versões derivadas, com o recorte já aplicado, geradas por um script a partir dos originais, que não mudam. Um teste refaz a geração e compara.
- **Referência visual dos controles:** as capturas mostram telas inteiras, não cada estado. Uma página de teste usa o CSS original e o Firefox instalado, com perfil descartável, para gerar as imagens. Elas ficam em `tests/visual/`, separadas de `referencias/`.
- **Vidro:** `Theme.blurAvailable` continua desligado por padrão. A ligação com o KWin entra com as superfícies, na Etapa 3.

## Decisões pedidas

**1. Fontes nativas**

| Alternativa | Avaliação |
|---|---|
| **A. Arquivos oficiais no repositório (recomendada)** | Dois arquivos, 380 KB, com licença e hash registrados. Trazem também letras fora do conjunto latino, como cirílico |
| B. Converter os arquivos do protótipo | Mesma aparência, mas em quatro arquivos partidos e sem os caracteres que a web deixou de fora |
| C. Pacotes do sistema | Não há pacote da Onest nos repositórios configurados |

**2. Contraste no modo normal**

| Alternativa | Avaliação |
|---|---|
| **A. Trocar pelo tom seguinte da própria paleta só onde não passa (recomendada)** | Nenhuma cor nova. O texto apagado dos painéis fica um pouco mais escuro, e o texto selecionado usa a cor de texto comum, com o ícone no destaque |
| B. Manter igual ao protótipo | Fidelidade total; alguns textos pequenos continuam difíceis de ler fora do alto contraste |

Nos dois casos, os contornos claros de campos e interruptores ficam como no protótipo (1,4 a 2,4:1) no modo normal. Escurecê-los mudaria o desenho aprovado; o alto contraste resolve.

## Riscos e recuperação

- **Texto em escala reduzida** pode perder nitidez em alguma escala de tela ou custar mais memória. É o primeiro item a provar; se falhar, volta ao arredondamento, com a diferença registrada.
- **Mudar `Theme` pode quebrar as provas.** Por isso todas são repetidas no fim.
- **O Firefox desenha letras de modo ligeiramente diferente do Qt.** A comparação mede posição e tamanho, e a diferença de cor fica registrada, sem limite inventado.
- **Máquina:** nada é instalado nem configurado fora do repositório. Preferências de teste usam diretórios próprios. Para desfazer, basta reverter o commit.

## Plano

1. Projeto CMake, configurações e `tools/check.sh`.
2. Teste de R2 contra o CSS; depois as correções de `Theme`.
3. Fontes, texto exato, símbolos e ícones.
4. Preferências e tradução.
5. Página de referência e controles, um por vez, com o teste antes.
6. Galeria, capturas e demonstração na janela aninhada.
7. ADR 0005, repetição das provas 0001 a 0010 e resultados.

## Evidências e limitações

Resultado de `tools/check.sh` em 2026-12-22: **todas as 16 verificações passam**, em 48 s, nas configurações de desenvolvimento, entrega e sanitizers.

| Requisito | Evidência |
|---|---|
| R1 | Numa cópia do repositório, um defeito de cada tipo: cada uma das 12 verificações o acusou |
| R2, R3 | 142 verificações contra o CSS e o JS congelados. Uma exceção: o preenchimento no alto contraste escuro |
| R4 | Fontes carregadas do módulo; hashes em `docs/recursos-e-licencas.md` |
| R5 | 27 amostras, a 85, 100 e 135%: até 0,5 px do Firefox na largura e o mesmo número de linhas |
| R6 | 19 ícones, 105 símbolos em dois tamanhos e 3 contornos, em 100, 125, 150 e 200%. Com os SVGs originais, o teste falha |
| R7 | 63 estados em dois temas: posição e tamanho até 1 px |
| R8 | 62 verificações de teclado, foco, nome, função, estado e área de clique |
| R9 | 35 pares de cores e 5 contornos, em 24 aparências |
| R10 | Seis páginas da galeria em alto contraste escuro e 135%; nenhum rótulo cortado a 85, 100 e 135% |
| R11 | Dois programas abertos: um clique em um muda o outro. 21 arquivos ou valores defeituosos voltam ao padrão |
| R12 | A verificação falha com texto novo sem tradução ou fora de `qsTr` |
| R13 | 18 capturas em `build/dev/tests/gallery/output`, nas três resoluções |
| R14 | 9 projetos com `ctest` completo e 20 conjuntos de integração passando. Processos, sockets e configurações do GNOME e do KDE iguais a antes. Nenhum processo restante |
| Cobertura | `src/settings`: 100% das linhas. Carregador da tradução: 8 de 10; não passam por teste o segundo motor QML no mesmo programa e o aviso de tradução ausente |

### Problemas que os testes acharam

1. **Sombra do Qt perde memória.** Cada `RectangularShadow` destruída deixa cerca de 6,5 KiB. O componente recriava sombras a cada troca de seleção; agora as mantém. Ver ADR 0005.
2. **Reforço de foco** só aparecia pelo teclado. No protótipo, vale também para clique e campos de texto. Corrigido.
3. **Botão principal com o mouse em cima** clareava demais quando um canal da cor já estava no máximo. Corrigido.
4. **Testes frouxos.** Os ícones eram comparados sobre fundo quase branco, onde o recorte errado não aparece, e os controles, com o fundo vazio na conta. Depois da correção, nove de dez defeitos pequenos plantados foram pegos; o décimo ganhou teste próprio.
5. **Restos de teste.** O executor em sessão aninhada deixava 6 MB por execução em `.orla-dev`. Corrigido, e as pastas foram apagadas.
6. **Nomes repetidos.** `FocusRing` e `Label` da prova de portais colidiam com os do módulo e foram renomeados. Um componente novo em `qml/Orla` exige repetir as provas da Etapa 1.

### Limitações

- **Comparação com o Firefox, não com o Chrome.** As capturas aprovadas vieram do Chrome, que põe alguns textos 1 px acima. Onde os dois discordam, segui a captura.
- Botões pressionados e textos soltos têm suavização um pouco diferente da do navegador. As sombras pequenas ficam levemente mais claras.
- Os contornos de campos e interruptores continuam claros no modo normal, como no protótipo.
- Sem placa de vídeo com shaders, as sombras não aparecem.
- Campos de texto ainda não têm menu de contexto; copiar e colar funcionam pelo teclado.
- A folha de conteúdo corta em retângulo: algo encostado no canto passaria do arredondado.
- O sanitizer não procura vazamentos nos cinco testes que usam a placa de vídeo, por causa do driver. Nos outros, procura.
- Leitores de tela foram testados pela interface de acessibilidade do Qt, não com o Orca.
- A moldura da janela da galeria é a do KWin. A do Orla entra na Etapa 4, e a transparência, na Etapa 3.
