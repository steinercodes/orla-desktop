# ADR 0004 — Bloqueio pelo kscreenlocker com tela própria; GDM agora, greetd como destino

- Estado: aceita pelo proprietário em 2026-12-22
- Data: 2026-12-22
- Origem: SPEC 0010

## Contexto

O KWin 6.8.4 não oferece `ext-session-lock`, o protocolo comum para telas de bloqueio. O único mecanismo é o kscreenlocker, que roda dentro do KWin, abre a tela por uma conexão privada e deixa a senha com um processo separado, que fala com o PAM.

A prova mostrou que ele carrega uma tela do Orla sem o `plasmashell` e mantém a sessão coberta em quase todas as falhas. Também mostrou pontos fracos que a tela, sozinha, não resolve.

O login é outra fronteira: cria a sessão, e quem responde por ele é o gerenciador de login.

## Alternativas

**Bloqueio**

| Alternativa | Avaliação |
|---|---|
| A. kscreenlocker com pacote próprio | Autenticação e cobertura do próprio compositor. O contrato com a tela é interno do KDE |
| B. Janela comum por cima de tudo | Proibida: não é uma fronteira de segurança |
| C. Outro bloqueador (swaylock e semelhantes) | Depende de `ext-session-lock`, que o KWin não tem |

**Login**

| Alternativa | Avaliação |
|---|---|
| GDM, já instalado | Oferece o Orla como mais uma sessão, sem trocar nada. A tela é a do GNOME |
| SDDM 0.21.0 | Aceita tema QML, mas responde a qualquer pergunta com a senha digitada; Wayland experimental; instala o Xorg |
| plasma-login-manager 6.8.4 | A tela é compilada no programa; identidade do KDE |
| greetd 0.10.3 com cliente próprio | Protocolo pequeno e documentado; perguntas sem limite; tela do Orla. Contas, sessões e energia ficam por nossa conta |

## Decisão

**Bloqueio: alternativa A.** O Orla fornece um pacote de tela. Autenticação, cobertura e reinício continuam com o kscreenlocker.

**Login: manter o GDM.** O greetd com cliente próprio é o destino, a confirmar na Etapa 6, em ambiente dedicado. Ele reaproveita a etapa de senha do bloqueio.

*Atualização de 2026-12-24:* a entrada pelo greetd e a volta ao GDM foram provadas numa máquina virtual (SPEC 0037). O GDM continua sendo o padrão, e a troca é escolha de quem instala: `modelos/LEIA.md`.

### O que a sessão do Orla precisa garantir

1. **Recusar-se a iniciar sem `kscreenlocker_greet`.** Sem ele, o KWin desbloqueia a sessão em vez de mantê-la fechada. No CachyOS ele já é dependência do pacote `kwin`; a verificação cobre instalações quebradas.
2. **Levar configuração própria e imutável** (`plasmashellrc` e `kscreenlockerrc` em `XDG_CONFIG_DIRS`): pacote de tela, senha sempre exigida, tolerância zero e bloqueio ao suspender. Sem isso, um ajuste da conta troca a tela ou dispensa a senha.
3. **Iniciar o KWin com `QT_IM_MODULES=compose`.** Sem isso, o Qt envia o conteúdo do campo de senha ao programa de teclado virtual, que a conta pode escolher.
4. **Nunca usar `--no-lockscreen`** ao iniciar o KWin.

### O que a tela precisa manter

1. O contrato fica separado do desenho. Um erro no desenho leva à nossa tela reserva, que funciona. A tela reserva do KDE, nesta versão, nunca aceita a senha.
2. A resposta nunca é enviada no mesmo instante da pergunta, porque o programa a perde.
3. No mínimo 2,1 s entre falhas. Com mais de três falhas seguidas em menos de 2 s cada, o programa desiste até ser reiniciado.
4. Depois de uma falha sem resposta, pedir outro processo de autenticação. O programa não o substitui sozinho.
5. A tela recebe só o que pode mostrar. O texto de um aviso oculto não chega a ela.

## Consequências e limites aceitos

- **Programas da mesma conta não são detidos por este bloqueio.** Um deles pode trocar a aparência da tela instalando um pacote com o mesmo nome, desenhar por cima dela (`kde_lockscreen_overlay_v1`; recebe cliques, não teclas) ou, segundo a documentação do systemd, pedir o desbloqueio ao `logind`. O bloqueio protege contra quem está diante do teclado. Impedir isso exigiria alterar o KWin ou isolar os programas.
- Sem teclado virtual na tela de bloqueio. Rever se o Orla vier a ser usado em telas de toque.
- `Esc` volta ao relógio e também apaga o monitor. É do próprio programa e não há opção para desligar.
- Com quatro quedas seguidas, só o `loginctl unlock-session` em outro terminal libera a sessão. A tela de emergência explica isso, com texto e aparência do KDE.
- O contrato entre o programa e a tela pode mudar sem aviso. Repetir as provas a cada atualização do KWin ou do kscreenlocker.
- Avisos na tela, troca de usuário e energia ficam para a Etapa 6.

## Reversão

Bloqueio: retirar o pacote e a configuração da sessão. Sem pacote algum, aparece a tela reserva do KDE, que não desbloqueia; é preciso indicar outro pacote no lugar. Login: nada foi trocado.

## Fontes

- Código do KWin e do kscreenlocker 6.8.4: https://download.kde.org/stable/plasma/6.8.4/
- https://github.com/sddm/sddm/tree/v0.21.0
- https://git.sr.ht/~kennylevinsen/greetd
