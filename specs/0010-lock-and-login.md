# SPEC 0010 — Bloqueio e login

- Estado: aprovada pelo usuário em 2026-12-22, com a exceção do laboratório isolado (decisão 1, alternativa A) e a direção do login (decisão 2); implementada e validada pelo usuário em 2026-12-22
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Bloqueio e login" (última da etapa)
- Depende de: SPECs 0001 a 0003 e 0008 (validadas)
- ADRs relacionados: ADR 0004

## Problema e objetivo

Bloqueio e login são duas fronteiras de segurança diferentes. O bloqueio protege uma sessão aberta e é imposto pelo compositor. O login cria a sessão e pertence ao gerenciador de login do sistema.

Provar que o KWin original mostra uma tela de bloqueio do Orla, em QML próprio e sem o Plasma Shell, mantendo a autenticação do sistema e uma saída segura quando algo falha. Escolher, com evidências, o caminho do login, sem instalar nem trocar nada.

## Escopo e fora de escopo

- No escopo: uma prova descartável em `tests/session-lock/`, que roda em um laboratório isolado com senha de teste; a tela de bloqueio e a etapa de senha das capturas 01, 02 e 04; a comparação dos gerenciadores de login.
- Fora do escopo: sua senha, o PAM e o `logind` reais, suspensão e desligamento reais, login real, instalação de pacotes, mudança no GDM. Avisos, agenda e mídia reais na tela bloqueada, troca de usuário e menu de energia ficam para a Etapa 6.

## Decisões pedidas ao proprietário

**1. Onde testar o bloqueio.** `docs/desenvolvimento-aninhado.md` proíbe testar PAM e bloqueio seguro na janela aninhada e exige ambiente dedicado. A proibição existe porque essa janela compartilha com o GNOME o barramento do sistema, o PAM e a sua conta.

| Alternativa | O que prova | Risco |
|---|---|---|
| **A. Laboratório isolado nesta máquina (recomendada)** | O mecanismo inteiro, com os programas originais, senha e usuário de teste | Baixo: o laboratório não enxerga o PAM, o `logind`, a pasta pessoal nem o nome da conta |
| B. Só a tela, com autenticação simulada | Aparência e estados. Não prova que o bloqueio funciona | Nenhum |
| C. Esperar outra instalação do sistema | Tudo, inclusive a senha real | Nenhum agora; a Etapa 1 fica aberta |

A alternativa A é uma exceção limitada a esta prova. A regra continua valendo para a janela de desenvolvimento, e a senha real continua exigindo ambiente dedicado.

**2. Direção do login.** Manter o GDM agora e registrar o greetd com cliente próprio como destino, a confirmar na Etapa 6. A comparação está abaixo.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Nada sai do laboratório. A sessão do GNOME não é marcada como bloqueada, nenhuma tentativa de senha conta para a sua conta, e nada é escrito fora dele | Autoteste que recusa iniciar sem isolamento; comparação antes, durante e depois | Verificado |
| R2 | O KWin original carrega a tela do Orla sem `plasmashell`. Uma configuração do Plasma na conta do usuário não a substitui | Processos, registro do programa e captura | Verificado |
| R3 | Bloqueada, a sessão não mostra nem alimenta nenhuma janela: nem barra, nem tela cheia, nem janela aberta depois. Atalhos globais não funcionam. A exceção do KWin para janelas sobre o bloqueio é medida | Pixels da captura; teclado e ponteiro sintéticos | Verificado |
| R4 | Só a resposta aceita pela autenticação desbloqueia. Senha errada, vazia, espera, conta travada e pergunta extra aparecem com a mensagem certa. A tela não consegue se desbloquear sozinha | Serviço de autenticação de teste; tela adulterada que tenta sair | Verificado |
| R5 | A senha não aparece em registro, argumento, variável de ambiente nem arquivo. O campo é limpo após cada tentativa, ao voltar e após 30 s sem uso | Busca pela senha de teste em toda a saída do laboratório | Verificado |
| R6 | Falhas mantêm o bloqueio: tela com erro, queda do programa uma e quatro vezes, reinício do KWin bloqueado | Falhas provocadas; cada resultado registrado, inclusive o ruim | Verificado |
| R7 | Bloqueia por comando, por inatividade e antes de suspender, sem tolerância: pede senha já no primeiro instante | `logind` de teste; tempo curto no lugar dos 15 min | Verificado |
| R8 | Cobre todos os monitores, em escalas diferentes, inclusive um ligado durante o bloqueio | Saídas virtuais da SPEC 0008 | Verificado |
| R9 | Reproduz as capturas 01, 02 e 04 com dados de teste. Legível em alto contraste, sem animação, texto a 135% e sem placa de vídeo. Uso completo por teclado, nomes acessíveis e aviso de Caps Lock | Medição ao lado do protótipo e testes QML | Verificado |
| R10 | Por padrão, avisos mostram só o nome do aplicativo; agenda e mídia ficam ocultas. O conteúdo escondido nem chega à tela de bloqueio | Teste do contrato de dados | Verificado |
| R11 | Comparação dos caminhos de login e decisão registrada em ADR, sem instalar nem executar gerenciador | Tabela abaixo e ADR 0004 | Verificado |
| R12 | Encerramento sem resíduos, GNOME intacto e provas anteriores sem regressão | Mesmas comparações das specs anteriores | Verificado |

## Referência visual e estados

`design/Bloqueio.dc.html` e as classes `.lk` em `design/orla-kit.css:307-328`; capturas `01-login`, `02-login-senha-errada` e `04-bloqueio`.

| Elemento | Medida |
|---|---|
| Relógio | 13,5% da largura, de 84 a 176 px, peso 300, algarismos tabulares |
| Papel de parede na etapa de senha | Desfoque de 26 px, ampliação de 1,06, camada `rgba(5,28,35,.5)` |
| Rosto | 116 px, contorno branco de 4 px a 85% |
| Campo de senha | 320 × 48, raio 24, contorno de 1,5 px; com foco, 2 px branco; com erro, 2 px `#ff9c86` |
| Botão "Entrar" | 48 de altura, branco, texto `#0d2a31`, peso 650 |
| Cartões | Raio 17, `rgba(10,40,48,.38)`, desfoque de 24 px |
| Erro | Tremor de 0,42 s, sem movimento quando as animações estão desligadas |

Na captura 01, o texto branco tem contraste entre 4,6:1 e 10,8:1. Com outros papéis de parede ele pode cair; o alto contraste usa fundo sólido.

**O que muda por segurança.** O protótipo tem uma trava visual, que `CLAUDE.md` proíbe portar:

| No protótipo | No Orla |
|---|---|
| Senha 1234, PIN e dica de senha | Não existem. A pergunta vem do PAM |
| "Remover a trava desta conta" | Não existe: contorna a autenticação |
| "Esqueci minha senha" | Continua, mas só explica como recuperar a conta |
| "Restam 2", espera de 30 s | Só as mensagens e a espera informadas pelo PAM |
| Entrar com um toque, sem senha | Não existe |
| "Convidado" | Só aparece quando houver outra conta e troca de usuário real (Etapa 6) |
| Bateria, rede e Bluetooth | Só com serviço real; ausentes, não aparecem |

## Arquitetura e capacidades

Inventário de 2026-12-22. Tudo o que a prova usa já está instalado: KWin e kscreenlocker 6.8.4, libplasma 6.8.4, bubblewrap 0.13.1, PAM 1.7.3.

**Como o bloqueio funciona.** Lido no código do KWin e do kscreenlocker 6.8.4 e confirmado pela prova:

- O KWin não oferece `ext-session-lock`, o protocolo comum para telas de bloqueio. O kscreenlocker é o único caminho sem alterar o KWin.
- O KWin inicia o programa de bloqueio por uma conexão privada. Com a tela bloqueada, só são desenhadas e recebem teclas as janelas dessa conexão, o teclado virtual e as exceções da tabela abaixo.
- A tela é um pacote `Plasma/Shell` com `contents/lockscreen/LockScreen.qml`, escolhido por `plasmashellrc` ou `PLASMA_DEFAULT_SHELL`. Isso usa a `libplasma`, não o processo `plasmashell`.
- A senha vai para um processo separado, que fala com o PAM. A tela só mostra a pergunta e devolve a resposta. Ela só pode sair depois que esse processo confirmar.

**Pontos fracos encontrados na leitura:**

| Situação | Comportamento no código | Tratamento proposto |
|---|---|---|
| O programa de bloqueio não existe ou não inicia | **A sessão é desbloqueada** | Dependência do pacote; a sessão Orla se recusa a iniciar sem ele |
| A tela do Orla tem erro de QML | Cai na tela reserva do KDE | Reserva própria e simples dentro do pacote; a do KDE vira a última opção |
| A tela reserva do KDE | Usa um módulo do `plasma-workspace`, que não é dependência do kscreenlocker | Não depender dela |
| O programa cai | Volta com desenho por software; após quatro quedas, tela de emergência que manda usar outro terminal | A tela do Orla precisa funcionar sem efeitos de placa de vídeo |
| Tolerância padrão de 5 s após inatividade | Mexer o mouse entra sem senha | Tolerância zero |
| Exceção para janelas sobre o bloqueio (`kde_lockscreen_overlay_v1`) | Qualquer programa não isolado pode pedir para aparecer por cima. Não desbloqueia, mas pode imitar o campo de senha | Medir e registrar na ADR; o Orla não usa a exceção. Impedir exigiria alterar o KWin |
| Configuração na pasta do usuário | Outro programa da mesma conta pode trocar a tela por uma falsa | Marcar como imutável na configuração da sessão, se a prova confirmar. Não protege contra um programa malicioso na mesma conta |

**Laboratório.** Um ambiente `bwrap` sem privilégios, com processos, rede e pastas próprios:

- `/usr` só para leitura; pasta pessoal, `/run` e `/etc/pam.d` vazios e temporários;
- conta fictícia "Visitante" no lugar da sua, para que nem o nome chegue ao teste;
- um único serviço PAM, com um módulo de teste que aceita a senha de teste e sabe errar, demorar, travar e fazer pergunta extra. Ele se recusa a carregar fora do laboratório e nunca é instalado;
- barramento do sistema próprio, com um `logind` de teste;
- KWin sem janela visível, sem acesso ao GNOME. Na demonstração, ele recebe apenas o socket gráfico.

**Tela.** Mostra só o que o processo de autenticação informa. A etapa de senha é um componente separado, para servir também ao login.

**Login.** Comparação por leitura de código e documentação, sem executar:

| | Tela do Orla | Perguntas extras de senha | Observações |
|---|---|---|---|
| **GDM 51.2 (atual)** | Não; tela do GNOME | Não verificado nesta leitura | Já funciona. Oferece o Orla como mais uma sessão, sem trocar nada |
| SDDM 0.21.0 | Sim, tema QML | **Não**: responde a qualquer pergunta com a senha digitada | Suporte a Wayland declarado experimental; instala o Xorg |
| plasma-login-manager 6.8.4 | Não; a tela é compilada no programa | Não avaliado | Identidade do KDE; exige `plasma-workspace` |
| **greetd 0.10.3 + cliente próprio** | Sim, um programa Qt comum | Sim, sem limite de perguntas | Protocolo pequeno e documentado; o PAM fica no greetd. Lista de contas, escolha de sessão e energia ficam por nossa conta |

Proposta: manter o GDM enquanto a sessão não estiver estável, como pede `docs/arquitetura.md`. Para o produto, greetd com cliente próprio, que reaproveita a etapa de senha do bloqueio. O SDDM foi avaliado primeiro, como previsto, e perde pelas perguntas extras.

## Riscos, segurança e recuperação

- **Sessão do GNOME:** sem isolamento, o bloqueador aninhado encontraria a sua sessão real no `logind` e a marcaria como bloqueada. Por isso o laboratório tem barramento próprio.
- **Sua conta:** o PAM desta máquina usa `pam_faillock` com os valores padrão, que travam a conta por 10 minutos após 3 senhas erradas. O modo `--testing` do programa de bloqueio também usa o PAM real. Ele nunca será executado fora do laboratório.
- **Senha real:** a demonstração mostra a senha de teste no terminal. Não digite a sua.
- **Módulo de teste:** instalado no sistema, seria uma porta dos fundos. Fica só em `tests/`, fora da compilação padrão, e verifica o laboratório antes de responder.
- **Interface do KDE:** o contrato entre o programa e a tela não é público nem estável. Repetir a prova a cada atualização do KWin ou do kscreenlocker.
- **Placa de vídeo:** é compartilhada com o GNOME, como nas provas anteriores.
- Retorno: encerrar o laboratório, que leva junto todos os processos, e remover `tests/session-lock/`. Nenhum arquivo do sistema muda.

## Plano de testes

1. Autoteste do laboratório, escrito e executado antes de qualquer bloqueio: PAM, `logind`, conta e pasta pessoal reais inacessíveis.
2. Tela mínima em QML, para confirmar que o KWin a carrega sem o Plasma Shell.
3. Bloqueio, desbloqueio e todas as respostas da autenticação.
4. Falhas, suspensão simulada, inatividade e monitores.
5. Tela completa: testes QML escritos antes do código, e comparação com as capturas.
6. Demonstração em janela para você: bloquear, errar, acertar e derrubar o programa.
7. ADR 0004 e repetição das provas 0001 a 0009.

**Critério de parada.** Paro e apresento alternativas se o isolamento não for completo, se a tela própria não carregar sem o Plasma Shell, ou se surgir um desbloqueio sem senha além do já descrito.

**Continua pendente para um ambiente dedicado (Etapa 6):** senha e PAM reais, suspensão real, terminal de recuperação, troca de usuário, login real e monitores físicos.

## Evidências e limitações

Tudo foi medido no laboratório, com os programas originais do KWin e do kscreenlocker 6.8.4, conta "Visitante" e senha de teste. Como repetir está no começo de cada arquivo em `tests/session-lock/integration/`.

| ID | Resultado |
|---|---|
| R1 | Conta, senhas, `logind`, rede, processos e pasta pessoal reais inacessíveis. Cada execução compara a marca de bloqueio do GNOME e a contagem de senhas erradas, antes e depois: iguais |
| R2 | O KWin carregou a tela do Orla sem `plasmashell`, cerca de 0,5 s após o pedido. Com a configuração da sessão, outro pacote escolhido na conta não a substitui; sem ela, substitui |
| R3 | Barra, tela cheia e janela aberta depois: nenhum pixel, tecla ou clique, desde o primeiro quadro. Atalhos globais param e voltam. A exceção do KWin aparece por cima e recebe cliques, mas nenhuma tecla |
| R4 | Só a senha certa abriu. Testados: senha errada, vazia, espera, seis erros seguidos, conta travada, pergunta extra, acentos, digital, sinais, chamadas da sessão e uma tela adulterada que tenta sair de seis formas |
| R5 | Senha ausente de registros completos, argumentos, ambiente e arquivos, inclusive após uma queda forçada. Outros programas não leem a memória do bloqueador |
| R6 | Ver a tabela abaixo |
| R7 | Bloqueia por comando e por inatividade, com senha exigida no primeiro instante. Ao receber o aviso de suspensão, bloqueou em 2 a 11 ms |
| R8 | Dois monitores, escalas 1 e 1,5; monitor ligado, desligado e perda de todos durante o bloqueio, sem nada exposto |
| R9 | Diferença média para as capturas 04, 01 e 02: 1,7, 1,2 e 1,3 em 255. Alto contraste acima de 12:1. Sem movimento: 1 quadro, contra 34 com animação. Teclado, nomes e Caps Lock em 38 testes da cena |
| R10 | Por padrão, só o nome do aplicativo e "Novo aviso". O conteúdo escondido não está no que é enviado |
| R11 | ADR 0004; nada instalado nem executado |
| R12 | Nenhum processo, socket ou arquivo restante. Processos, configurações, barramento e arquivos do GNOME iguais aos de antes. Provas 0001 a 0009 repetidas sem falha. Na 0010: 7 testes no `ctest` e 54 no laboratório |

**O que acontece quando algo falha (R6):**

| Falha | Resultado |
|---|---|
| Erro no desenho da tela | Tela reserva do Orla; a senha funciona |
| Tela derrubada até três vezes | Volta bloqueada, sem efeitos; a senha funciona |
| Processo de autenticação derrubado | Substituído; a senha funciona |
| KWin derrubado com a tela bloqueada | Volta bloqueado |
| Quatro quedas seguidas | Continua bloqueada, com a tela de emergência. Só o sistema libera |
| Pacote ausente ou com erro no contrato | Continua bloqueada na tela reserva do KDE, **que nunca aceita a senha**. Só o sistema libera |
| Programa de bloqueio ausente | **A sessão é desbloqueada.** A sessão do Orla precisa se recusar a iniciar assim |

**Defeitos que a prova encontrou e foram corrigidos na tela:**

1. O kscreenlocker perde a resposta enviada no mesmo instante da pergunta. É o que inutiliza a tela reserva do KDE.
2. O Qt enviava o conteúdo do campo de senha ao programa de teclado virtual. Corrigido na configuração da sessão.
3. O processo de autenticação perdido não voltava.
4. Um erro em componente compartilhado derrubava também a tela reserva. O contrato ficou separado do desenho.
5. O campo de senha não voltava a receber foco por `Tab`, e o menu de acessibilidade perdia o foco a cada mudança.

**Limitações:**

- Autenticação, `logind` e suspensão são de teste. O PAM real, a suspensão real, o terminal de recuperação e o login continuam pendentes para a Etapa 6. Nesta versão, o bloqueador não pede ao sistema para adiar a suspensão; o KWin adia por outro motivo, apagar as telas. Só a suspensão real mostra se a ordem basta.
- Um programa da mesma conta pode trocar a aparência da tela com um pacote de mesmo nome, desenhar por cima dela ou, em princípio, pedir o desbloqueio ao `logind` (ADR 0004).
- `Esc` volta ao relógio e apaga o monitor. A tecla seguinte só o acende.
- Teclas digitadas no meio segundo antes de a tela aparecer se perdem. Não chegam à sessão.
- Não há teclado virtual na tela de bloqueio.
- Com "Mostrar senha" ligado, um programa de acessibilidade lê a senha, como qualquer pessoa diante da tela. Oculta, ele só recebe bolinhas. O Qt não dá nome ao campo de senha; o nome está no grupo em volta.
- O Qt ignora fontes web instaladas no sistema. A tela carrega as dela; o produto precisa dos arquivos TTF da Onest.
- Diferenças visuais restantes: até 2 px em alguns textos e letras de 14 px no lugar de 13,5. O Qt não recorta o brilho do ícone SVG do aplicativo de teste. Ícones e tamanhos ficam para a Etapa 2.
- Fora da prova: leitor de tela real, papéis de parede claros sem alto contraste, toque, GPU de outros fabricantes.

Fontes:

- https://download.kde.org/stable/plasma/6.8.4/ (kwin, kscreenlocker, libplasma, plasma-login-manager)
- https://github.com/sddm/sddm/tree/v0.21.0, `src/daemon/Display.cpp` e `ChangeLog`
- https://git.sr.ht/~kennylevinsen/greetd, `man/greetd-ipc-7.scd`
