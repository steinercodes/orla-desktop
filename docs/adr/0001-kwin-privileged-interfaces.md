# ADR 0001 — Interfaces privilegiadas do KWin

- Estado: aceita pelo proprietário em 2026-12-22
- Data: 2026-12-22
- Origem: SPEC 0001 (ressalva 1) e SPEC 0003 (descoberta 1)

## Contexto

`docs/arquitetura.md` e `docs/roteiro.md` supõem que o KWin só libera lista de janelas, entrada sintética e captura a programas autorizados por desktop entry. No KWin 6.8.4 instalado, um processo comum do mesmo usuário usou essas funções sem autorização.

O código oficial explica a diferença:

- KWin 6.4.0: `allowInterface()` recusava as interfaces da lista restrita, salvo se o desktop entry do executável as pedisse em `X-KDE-Wayland-Interfaces`.
- KWin 6.8.4: `allowInterface()` recusa a lista restrita somente a clientes isolados (`isSandboxed()`), identificados por `wp_security_context_v1`. O desktop entry não é mais consultado.
- KWin 6.8.4: `org.kde.KWin.ScreenShot2` não verifica quem chama.

Os textos do mecanismo antigo também não existem nos binários instalados. A versão em que a mudança ocorreu, entre 6.4 e 6.8, não foi determinada.

## Alternativas

| Alternativa | Avaliação |
|---|---|
| A. Aceitar o modelo do KWin e documentar o limite | Sem código extra; proteção real só para aplicativos isolados |
| B. Restaurar a checagem com patch no KWin | Proibida pelas decisões fechadas do projeto |
| C. Orla abrir aplicativos externos por um socket restrito | Proteção aparente: o aplicativo ainda alcançaria o socket principal e o D-Bus da sessão |
| D. Fixar uma versão antiga do KWin | Incompatível com a rolling release |

## Decisão

Alternativa A:

1. O Orla não promete proteção contra programas não isolados do próprio usuário.
2. Aplicativos não confiáveis devem ser usados isolados (Flatpak). As telas de permissões só afirmam controle sobre aplicativos isolados.
3. O aceite "rejeição de acesso não autorizado" passa a ser testado com um cliente isolado.
4. `X-KDE-Wayland-Interfaces` não é necessário no KWin 6.8.4. A entrada instalada, `resources/programs/orla-shell.desktop`, não o tem.

## Consequências

- Um programa malicioso não isolado, do mesmo usuário, pode ler janelas, simular entrada e capturar a tela da sessão.
- `kde_lockscreen_overlay_v1` também está liberado a clientes não isolados. O efeito sobre o bloqueio não foi avaliado e deve ser examinado antes da Etapa 6.
- O comportamento depende da versão: repetir o teste de rejeição a cada atualização relevante do KWin.

## Reversão

Se o KWin voltar a oferecer autorização por programa, revisar este ADR e restringir o acesso ao `orla-shell`.

## Fontes

- https://github.com/KDE/kwin/blob/v6.8.4/src/wayland_server.cpp
- https://github.com/KDE/kwin/blob/v6.4.0/src/wayland_server.cpp
- https://github.com/KDE/kwin/blob/v6.8.4/src/plugins/screenshot/screenshotdbusinterface2.cpp
