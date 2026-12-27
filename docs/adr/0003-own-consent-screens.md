# ADR 0003 — Telas próprias de consentimento para captura e compartilhamento

- Estado: aceita pelo proprietário em 2026-12-22
- Data: 2026-12-22
- Origem: SPEC 0009

## Contexto

No KWin, só o backend de portais do KDE oferece captura. Testado sem o Plasma Shell, ele mostra as telas, mas:

- só publica captura e compartilhamento se `XDG_CURRENT_DESKTOP` for exatamente `KDE`. Em uma sessão `Orla`, eles não existem;
- as telas usam Kirigami e Breeze, identidade que `CLAUDE.md` não aceita;
- "sem perguntar na próxima vez" já vem marcado no compartilhamento;
- fechar com `Esc` a pergunta de captura grava uma recusa permanente;
- o único aviso de compartilhamento é um ícone de bandeja.

## Alternativas

| Alternativa | Avaliação |
|---|---|
| A. Backend próprio só para permissão, captura e compartilhamento | Identidade do Orla e consentimento mais restrito; mais código, e usa um protocolo do KDE sem garantia de estabilidade |
| B. Backend do KDE, declarando `KDE` só no processo dele | Pouco código; uso sem suporte, identidade do KDE e os problemas acima |
| C. Não oferecer captura | Contraria `docs/arquitetura.md`, que exige compartilhamento com consentimento |

## Decisão

Alternativa A, com estes limites:

1. O backend serve três interfaces: permissão, captura e compartilhamento. Não anuncia controle remoto, monitor virtual nem escolha de cor.
2. Abrir e salvar arquivos continua com um backend mantido, o do GTK, que fica todo em português e não depende do Plasma. A tela própria de arquivos fica para o aplicativo Arquivos (Etapa 7), que tem o design dela.
3. As telas seguem o diálogo do protótipo (`.veil` e `.dlg` em `design/orla-kit.css`).
4. Regras de consentimento: nada vem selecionado; o foco inicial é em "Cancelar"; nenhuma escolha de compartilhamento é lembrada; `Esc` não grava recusa; programas não identificados são perguntados a cada captura.
5. Enquanto houver compartilhamento, um aviso fica visível, com o comando de encerrar.
6. O acesso ao KWin é por `zkde_screencast_unstable_v1` e `org.kde.KWin.ScreenShot2`, os mesmos recursos que o backend do KDE usa. Não há alternativa pública no KWin 6.8.4.

## Consequências

- `zkde_screencast_unstable_v1` avisa que é detalhe de implementação do KDE e pode mudar sem nova versão. Repetir os testes a cada atualização do KWin. Se ele faltar, a captura é informada como indisponível.
- O arquivo do protocolo (LGPL-2.1-or-later) é mantido no repositório, porque o pacote `plasma-wayland-protocols` não está instalado.
- O Orla passa a responder pela segurança dessas telas.
- O backend é um processo separado do shell. O KWin retira da transmissão da tela as janelas do processo que a pediu; no mesmo processo, a barra e a dock sumiriam do que é compartilhado.
- Para programas identificados, o serviço central guarda a resposta à captura. O aplicativo Configurações precisa mostrar e revogar essas permissões.
- As permissões ficam no registro do sistema de portais, que é o mesmo do GNOME e do KDE quando o usuário alterna entre sessões. O Orla só escreve quando não há nada definido.

## Reversão

Remover o backend da configuração de portais. A captura deixa de existir, ou volta ao backend do KDE conforme a alternativa B.

## Fontes

- https://github.com/flatpak/xdg-desktop-portal/tree/1.22.2/data
- https://github.com/KDE/plasma-wayland-protocols/tree/v1.22.0
- Código do `xdg-desktop-portal-kde` 6.8.4, `src/desktopportal.cpp`
