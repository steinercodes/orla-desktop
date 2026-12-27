# ADR 0017 — Contas pelo AccountsService, senha pelo `passwd` e entrada como cliente do greetd

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0024
- Completa: ADR 0004

## Contexto

O protótipo guarda contas, PIN e senhas no navegador. No produto, elas são do sistema. O ADR 0004 manteve o GDM e deixou o greetd com cliente próprio como destino. Falta decidir quem administra as contas, como a senha muda e como fica a tela de entrada.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Contas | AccountsService, com a autorização do polkit | Já está no sistema e o GDM o usa. O Orla não escreve em arquivo de conta |
| Própria senha | `/usr/bin/passwd`, pela entrada e saída dele | Confere a senha atual com o PAM e avisa os módulos que dependem dela |
| Senha de outra conta | Embaralhada com a `libcrypt` do sistema. Só o resultado vai ao serviço | A senha não passa pelo barramento |
| Trocar de conta | Primeiro bloqueia, depois pede ao gerenciador de login a tela de entrada | A sessão deixada para trás fica sempre fechada |
| Tela de entrada | `orla-login`, com a mesma cena do bloqueio e a mesma etapa de senha. Fala só com o greetd | Um só código recebe senhas. Quem fala com o PAM é o greetd |
| Quem a abre | `orla-start --login`: KWin sem X11, sem atalhos e sem bloqueador, e só a tela de entrada | Não há sessão para bloquear, e nada mais deve abrir ali |
| Conta sem senha | Espera a pessoa confirmar | A tela pergunta ao abrir. Sem isso, ligar o computador entraria sozinho na última conta |
| Lista de contas indisponível | Depois de 5 s, a tela pergunta o nome da conta | Um serviço com defeito não pode deixar todos do lado de fora |
| Ativação | Nenhuma. O GDM continua. O pacote leva os modelos e o roteiro de ida e volta (`modelos/LEIA.md`) como documentação | Trocar o gerenciador de login é decisão da pessoa. A troca foi provada em máquina virtual (SPEC 0037) |
| Pasta da entrada | `/var/lib/orla-login`, criada por `orla-login.conf` | A conta do greetd não tem pasta, e sem ela a entrada esquecia a última pessoa e a sessão |

## Consequências

- A tela de entrada roda na conta `greeter` e não lê as preferências de ninguém. Usa a aparência padrão do Orla e a imagem que cada conta tem no AccountsService.
- A imagem escolhida em Configurações é copiada para o AccountsService. Ela aparece também no GDM.
- O greetd mantém uma sessão por vez. Com ele, trocar de conta sem sair não é possível, e a linha em Configurações fica indisponível, com o motivo.
- As respostas do `passwd` são reconhecidas pelo texto em inglês. Um módulo do PAM com perguntas próprias faz a troca falhar com um aviso geral, sem mudar nada.
- Um erro que feche a tela de entrada fecha também o KWin dela. O greetd decide se abre outra.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Ler e escrever contas com `useradd` e `/etc/passwd` | Exigiria um programa próprio com poder de administração |
| Falar com o PAM direto, para trocar a senha | O programa precisaria rodar como administrador |
| PIN próprio, "Entrar sem trava" e dica de senha | Enfraquecem a conta inteira, e as regras do projeto não permitem |
| Outra cena para a entrada | Dois lugares para receber senha, com os mesmos cuidados |
| Ativar a sessão da outra pessoa diretamente | Poderia mostrar uma sessão aberta sem senha |

## Reversão

Retirar `orla-login`, a seção "Contas" e a opção `--login` do `orla-start`. As contas e as senhas continuam como o sistema as deixou.

## Fontes

- Manual `greetd-ipc(7)` e `greetd(5)`, versão 0.10
- Descrições em `/usr/share/dbus-1/interfaces/org.freedesktop.Accounts*.xml` e em `/usr/share/polkit-1/actions`
- Código do Linux-PAM 1.7.3: `misc_conv` e `pam_unix`
