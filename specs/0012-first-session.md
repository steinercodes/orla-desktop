# SPEC 0012 — Primeira sessão do Orla

- Estado: aprovada pelo usuário em 2026-12-22, com as decisões 1A e 2A; implementada e validada em 2026-12-23
- Data: 2026-12-22
- Etapa do roteiro: 3 (Primeira sessão Orla)
- ADRs relacionados: 0001 (interfaces do KWin), 0005 (base), 0006 (estrutura da primeira sessão)

## Problema e objetivo

As provas mostraram, uma por vez, que o KWin original permite barra, doca, vidro, vários monitores e controle de janelas reais. A Etapa 2 entregou tokens e controles. Falta juntar tudo num ambiente em que se possa entrar e trabalhar.

O objetivo é abrir, na janela do KWin aninhado, uma sessão do Orla com papel de parede, barra, doca, relógio, menu de aplicativos e os seis estilos, sem o plasmashell, usando aplicativos externos reais.

## Escopo

**Parte A, sessão e superfícies**

1. Programa `orla-shell` e um supervisor, `orla-session`, que o reabre se ele cair.
2. `tools/run-orla.sh`, que abre a sessão na janela aninhada e guarda as preferências entre uma abertura e outra.
3. Papel de parede por monitor, barra em todos e doca no principal.
4. Vidro do KWin, com troca imediata para sólido.
5. Medidas dos seis estilos, calculadas pela mesma regra do protótipo.

**Parte B, uso**

6. Barra: menu do Orla, nome do aplicativo ativo, menu Janela, data e hora, áreas de trabalho.
7. Doca: aplicativos fixados e abertos, indicador, ampliação, dica, ocultação automática, nomes das janelas (estilo Cais) e menu de cada aplicativo.
8. Menu de aplicativos: favoritos, todos os instalados, busca e teclado.
9. Relógio na área de trabalho.
10. Seletor de estilos.

**Fora do escopo**

- Painéis de som, rede e energia, avisos e agenda (Etapa 5).
- Visão geral, atalhos globais, moldura do Orla, tela de Configurações, arrastar ícones da doca (Etapa 4). Até lá, as janelas usam a moldura padrão do KWin.
- Bloqueio e desligamento reais (Etapa 6). Arquivos, lixeira, busca de arquivos e ícones na área de trabalho (Etapa 7).
- Instalação e entrada pela tela de login (Etapas 6 e 8).

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | `tools/run-orla.sh` abre a sessão na janela aninhada, sem plasmashell nem outro programa do Plasma Shell em execução. "Sair" encerra tudo | `shell_session`: programas durante e depois; saída 0 e nenhum resto | Atendido |
| R2 | Nos seis estilos, barra, doca e área útil ficam onde o protótipo as coloca, até 1 px, em 1280 × 800, 1440 × 900, 1920 × 1080 e 2560 × 1080 | `tst_shell` contra `O.L()` do protótipo; `shell_layout` com a geometria informada pelo KWin, nos quatro tamanhos | Atendido |
| R3 | A aparência corresponde às capturas 03, 08 e 17 a 23, no que faz parte desta etapa | `shell_drawing` contra o protótipo no Firefox; folhas lado a lado com as capturas 08, 10 e 17 a 23 | Atendido, com as diferenças abaixo |
| R4 | Trocar de estilo vale na hora, sem fechar janelas. Janela maximizada acompanha a nova área útil | `shell_layout`: seis estilos em sequência, com janelas abertas, uma delas maximizada | Atendido |
| R5 | Pela doca é possível abrir, ativar, minimizar, restaurar e fechar Firefox e Alacritty reais, com uma e com várias janelas | `shell_applications`: Firefox e Alacritty reais, com uma e com várias janelas | Atendido |
| R6 | Janela maximizada ou encaixada na metade da tela não cobre barra nem doca, e nada rouba cliques fora das partes visíveis | `shell_layout`: maximizada, metade direita e cliques ao redor | Atendido |
| R7 | O menu de aplicativos lista os programas instalados, encontra por nome e descrição sem depender de acento, e abre com Enter. Programa que não abre mostra o motivo | `tst_launcher`, `shell_applications`, `shell_keyboard` | Atendido |
| R8 | Nenhum comando passa por um interpretador de shell. Campos de `Exec` são tratados por biblioteca mantida | `tst_launcher` e `shell_applications`, com `$(…)`, aspas e campos | Atendido |
| R9 | Matar o `orla-shell` não fecha aplicativos. Ele volta sozinho com o mesmo estilo e a mesma lista de janelas. Quedas repetidas levam a um modo seguro, sem laço infinito | `shell_failures`, `test_supervisor`, `tst_restart_policy` | Atendido |
| R10 | Preferência corrompida ou inválida volta ao padrão. Fechar e abrir a sessão mantém as escolhas. Nada é gravado nas configurações do KDE ou do GNOME | `shell_failures`, `shell_session`, `tst_desktop`; comparação da máquina | Atendido |
| R11 | Sem desfoque, em economia ou em alto contraste, tudo fica sólido e legível. A ausência de capacidade nunca impede a abertura | `shell_failures`: desfoque desligado e religado com a sessão aberta, alto contraste, vidro 0 | Atendido; economia só pela preferência |
| R12 | De 1 a 3 monitores, conectar, desconectar e trocar o principal reposiciona tudo. Escalas de 100, 125, 150 e 200% ficam nítidas | `shell_monitors`, com 1 a 3 monitores simulados e quatro escalas | Atendido em simulação |
| R13 | Menus, menu de aplicativos e seletor funcionam só com teclado. Barra e doca aceitam navegação por teclado quando chamadas. Tudo tem nome, função e estado | `qml_shell` e `shell_keyboard` | Atendido; sem teste com o Orca |
| R14 | Textos em português, sem cortes a 85, 100 e 135%. Movimento reduzido remove as animações | `qml_shell`: seis estilos a 85, 100 e 135%, e movimento desligado | Atendido |
| R15 | Tempo de abertura, memória e uso de CPU em repouso, com e sem vidro, registrados como linha de base | `tests/shell/measure.py` | Registrado abaixo |
| R16 | `tools/check.sh` completo e provas 0001 a 0010 passando, sem resíduos e com o GNOME intacto | `tools/check.sh`, provas repetidas e comparação da máquina | Atendido |

## O que já foi medido

Somente leitura e rascunhos fora do repositório, em sessões sem janela visível:

1. **Área útil.** Uma reserva invisível por borda, separada do que se vê, deu a área exata nos seis estilos em 1440 × 900, trocando de um para outro com tudo aberto. É mais simples que a prova da SPEC 0003, que somava margens à barra e à doca.
2. **A troca só vale após um novo quadro.** Mudar a reserva ou a borda de uma superfície aberta não tem efeito até ela ser redesenhada. É preciso pedir o quadro; sem isso, a área útil ficou errada.
3. **Menus.** Um menu aberto a partir da barra aparece no lugar certo, recebe o teclado, fecha com Esc ou clique fora e devolve o foco à janela anterior.
4. **Bibliotecas.** KService, KIO, KWindowSystem, LayerShellQt, KWayland e libkscreen já estão instaladas. Nada a instalar.
5. **Queda do shell.** Na sessão aninhada, o KWin termina junto com o programa que ele iniciou. Se esse programa fosse o `orla-shell`, uma queda fecharia tudo. Daí o supervisor.

## Referência visual

Capturas `03`, `08`, `10` (cartões de estilo) e `17` a `23`; classes `.strip`, `.isl`, `.dock`, `.dk`, `.panel`, `.lapp`, `.menu` e `.wgt` de `design/orla-kit.css`; regras `O.L()`, `O.mini()` e `O.STYLES` de `design/orla-janelas.js`.

Diferenças previstas, a registrar na comparação:

- O KWin tem uma só intensidade de desfoque; o protótipo usa outra atrás do menu de aplicativos.
- O campo de busca diz "Procurar aplicativos", porque arquivos só entram na Etapa 7.
- Aplicativos externos aparecem com o próprio ícone, também quando são instalados com a sessão aberta. Navegador e terminal usam os ícones do protótipo.

## Arquitetura

```
src/surfaces/     posição, reserva, região de clique e vidro
src/compositor/   janelas, áreas de trabalho e monitores (interface própria + adaptador do KWin)
src/launcher/     aplicativos instalados, busca e abertura
src/shell/        orla-shell: estilos, medidas, barra, doca, menus, papel de parede
src/session/      orla-session: supervisor
src/settings/     preferências, ampliadas com estilo, doca e barra
tools/run-orla.sh sessão de desenvolvimento
```

- **Código das provas:** serve de ponto de partida, mas entra revisto, com testes do produto. As provas continuam separadas.
- **Janelas e áreas de trabalho:** biblioteca `KWayland::Client`, atrás de uma interface própria que os testes substituem. O KWin decide; a doca mostra o que ele informa.
- **Abrir aplicativos:** KService para descobrir e KIO, só a parte sem interface, para tratar `Exec`. É o parser maduro que `docs/arquitetura.md` pede. O aplicativo fica independente do shell.
- **Medidas:** função pura em C++, comparada com o próprio `O.L()` executado no Firefox, em vez de números copiados à mão.
- **Menus, painéis e dicas são reaproveitados**, não recriados, por causa do vazamento de sombra do Qt achado na Etapa 2.
- **Comandos do shell** (abrir o menu, levar o teclado à barra ou à doca) ficam numa interface D-Bus pequena, que os atalhos da Etapa 4 usarão.

## Decisões pedidas

**1. O que ainda não tem função real:** Wi-Fi, som, bateria, avisos, visão geral, lixeira, menus Ir e Ajuda, botões de bloquear e desligar, e os nove aplicativos próprios

| Alternativa | Avaliação |
|---|---|
| **A. Só aparece quando funcionar (recomendada)** | Nada na tela é falso. A barra e a doca ficam mais vazias que nas capturas até as etapas seguintes. A doca começa com Navegador e Terminal, e cada aplicativo próprio entra quando ficar pronto |
| B. Aparece desativado, com o motivo | Mais parecido com as capturas, mas com cerca de vinte itens que não fazem nada |

**2. Seletor de estilos:** o lugar definitivo é a tela de Configurações, que só chega na Etapa 4

| Alternativa | Avaliação |
|---|---|
| **A. Janela própria com os seis cartões da captura 10 (recomendada)** | Aberta pelo menu do Orla e pelo clique direito na área de trabalho. Os cartões passam para Configurações na Etapa 4 |
| B. Só um menu com os seis nomes | Mais rápido de fazer, sem as miniaturas |

## Riscos e recuperação

- **Os aplicativos abertos são reais.** O Firefox deve usar um perfil vazio da sessão, sem tocar no seu; confirmo isso antes de ligá-lo à doca. O terminal, porém, acessa seus arquivos de verdade, como qualquer outro.
- **Desligar ou bloquear por engano a máquina:** nenhum comando de energia ou bloqueio entra nesta etapa. "Sair" encerra só a janela aninhada.
- **KIO pode depender de serviços ausentes na sessão aninhada.** É a primeira coisa a provar. Se falhar, uso só o parser dele e abro o processo diretamente.
- **O KWin pode mudar a interface de janelas.** O acesso fica num único adaptador, e o teste é repetido a cada atualização.
- **Máquina:** nada é instalado nem configurado fora do repositório. As preferências da sessão ficam em `.orla-dev/`, ignorada pelo Git. Para desfazer, basta reverter o commit.

## Plano

1. Provar a abertura de aplicativos e o supervisor, com testes de queda.
2. Medidas dos seis estilos contra o protótipo; reservas e superfícies.
3. Papel de parede, vidro, monitores e escalas.
4. Janelas reais e doca.
5. Barra, relógio, áreas de trabalho e menus.
6. Menu de aplicativos e seletor de estilos.
7. Capturas, acessibilidade, medições e ADR 0006.
8. Repetição de todas as provas e demonstração, com a sessão aberta para você usar.

## Evidências e limitações

Resultado de `tools/check.sh` em 2026-12-22: **todas as 16 verificações passam**, em 3 minutos, nas configurações de desenvolvimento, entrega e sanitizers. São 51 conjuntos de teste em cada uma, 24 deles com o shell aberto numa sessão KWin própria. A sessão completa, `shell_session`, só vale para a versão de desenvolvimento, que é a que `tools/run-orla.sh` abre.

Provas 0001 a 0010 repetidas: 9 projetos com `ctest` e 20 conjuntos de integração, todos passando. Processos do GNOME, preferências, configurações do KDE e sockets iguais aos de antes. Nenhum processo restante, nada em `~/.config/orlarc`.

### Linha de base (R15)

Um monitor simulado de 1440 × 900, na RTX 4060 Ti, com `python3 tests/shell/measure.py`:

| Medida | Com vidro | Sólido |
|---|---|---|
| Abertura | 0,35 a 0,40 s | 0,34 a 0,38 s |
| Memória própria do shell | 200 a 240 MiB | 219 a 240 MiB |
| Memória com a parte dividida com outros programas | 256 a 295 MiB | 277 a 295 MiB |
| Processador em repouso, shell e KWin | 0,00% | 0,00% |

São os extremos de três medições: duas da versão de desenvolvimento e uma da versão de entrega. As duas versões e os dois materiais ficam dentro da mesma variação. A abertura inclui até 0,15 s da própria medição. Sem meta: os números servem para comparar versões futuras.

### Diferenças em relação às capturas

- **Itens ausentes**, pela decisão 1A: ícones da área de trabalho, menus Ir e Ajuda, som, rede, bateria, avisos, agenda, lixeira, Configurações, bloquear e desligar.
- **Moldura das janelas:** a do KWin, até a Etapa 4.
- **Nomes reais:** a doca anuncia "Firefox" e "Alacritty", com o ícone e a posição dos slots do protótipo.
- **Doca que se esconde (Farol):** espera 360 ms antes de sair. No protótipo ela sai na hora, e fugia do mouse ao cruzar o vão até ela.
- **Menu de aplicativos:** o desfoque atrás dele é o mesmo das outras superfícies, porque o KWin só tem uma intensidade.
- Fora isso, as posições dos seis estilos são iguais às do protótipo, até 1 px.

### O que mudou em relação ao plano

1. **Menus não são popups.** O KWin os empurrava para dentro da área útil. Agora são uma superfície própria; ver ADR 0006.
2. **Do KIO, só o parser.** O restante abriria telas e terminais do KDE. Ele também entregaria a `/bin/sh` um `Exec` com caracteres de shell fora de aspas; o Orla recusa esses comandos.
3. **Medidas do protótipo:** a regra `O.L()` é executada pelo motor JavaScript do Qt, sem navegador. O Firefox gera só a referência do desenho.

### Problemas que os testes acharam

1. **Sombra atrás do vidro.** A do Qt escurecia a barra e a doca; em CSS a sombra não entra na caixa. Trocada por um shader próprio.
2. **Menu preso ao clicar em outro monitor.** Corrigido com uma superfície transparente nos demais.
3. **Teclado preso na barra** depois de escolher uma linha do menu. Corrigido.
4. **Esc no menu de aplicativos** limpava a busca em vez de fechar, ao contrário do protótipo. Corrigido.
5. **Leitor de tela** anunciava duas vezes o nome dos botões da barra. Corrigido.
6. **Lista alterada durante o laço** ao sair da sessão, achada pelo sanitizer. Corrigida.
7. **Compilador QML do Qt 6.12.1** falha com enumerações de tipo menor. Contornado e anotado no código.
8. **Nome cortado na doca lateral**, achado pelo proprietário em 2026-12-26. A superfície reservava 60 px, que bastam para a altura do nome, mas não para a largura. Agora ela tem a largura do maior nome, até metade do monitor. Nomes nas pontas de uma doca embaixo ou em cima também não saem mais da tela. Testes: `shell_layout_the_names_beside_a_dock_on_the_side`, `dockKnowsTheWidestName` e `namesStayOnTheMonitor`.

### Limitações

- **Sessão experimental, sem bloqueio nem login.** A proteção continua sendo a do GNOME.
- **Aplicativos não ficam confinados:** usam a rede e alcançam os arquivos do usuário. A pasta pessoal separada só evita misturar configurações.
- Monitores e escalas foram testados em simulação. Teclado e mouse dos testes são sintéticos.
- Um shell travado, sem cair, não é reaberto; falta um vigia (Etapa 6).
- A memória do shell varia até 40 MiB de uma abertura para outra, e em parte dos testes saltou cerca de 30 MiB uma única vez. Não cresce com o uso repetido; a causa não foi identificada.
- O relógio não acompanha uma troca de fuso horário com a sessão aberta.
- A economia de energia só reage à preferência; ainda não há leitura da bateria.
- Se o KWin mudar a interface de janelas, a doca pode deixar de mostrar as abertas. Repetir `shell_*` a cada atualização.
- Sem placa de vídeo com shaders, as sombras não aparecem.
- A acessibilidade foi testada pela interface do Qt, não com o Orca.
- O sanitizer não procura vazamentos nos testes que usam a placa de vídeo, por causa do driver.

### Fica para a Etapa 4

Encaixe com prévia, atalhos globais, visão geral, moldura do Orla, ícone da janela, Configurações, arrastar ícones da doca e escolha do terminal.
