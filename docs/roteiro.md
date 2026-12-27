# Roteiro e critérios de entrega

Uma etapa por vez, sem mudanças privilegiadas ou instalação sem autorização. Cada etapa gera evidências, testes, limitações e plano de reversão. O design permanece aprovado: não redesenhar durante implementação.

## Etapa 0 — Inventário e planejamento

Ler CLAUDE.md, documentação, dados e protótipo; auditar versões reais, pacotes, serviços, GPU e protocolos. Identificar incompatibilidades e decidir dependências não visuais. Propor comandos de prova sem executá-los até aprovação, revisar caminhos isolados e planejar backup/recuperação para ações futuras de sistema.

Aceite: relatório de ambiente e matriz de capacidades, ADRs mínimos, nenhuma mudança no host.

## Etapa 1 — Provas de risco (sem construir o produto inteiro)

Primeira prova prática obrigatória: abrir KWin vazio/uma janela gráfica aninhada via tools/run-nested.sh, após inventário e aprovação. Fechar e verificar que a sessão principal continua operando; repetir para um cliente Qt de teste. Só então criar o primeiro esqueleto do shell.

Preparar demos pequenas e descartáveis:

| Prova | Aceite objetivo |
|---|---|
| Superfícies via LayerShellQt | Fundo, 3 ilhas, dock, zona exclusiva, região de entrada e teclado; cliques transparentes passam, maximização respeita bordas |
| Janelas reais | Firefox e aplicativo Qt de teste aparecem na lista; foco, minimizar, restaurar, fechar, mudar de área; identidade correta e rejeição de acesso a cliente isolado (ADR 0001) |
| Vidro | Capacidade negociada, recortes verificáveis, criação/destruição repetida sem erro; desligado, economia, alto contraste e fallback sólido |
| Decoração | Plugin mínimo KDecoration3 carrega; testar GTK/CSD, Qt e XWayland sem prometer alterar CSD, fallback funciona se plugin falhar |
| Efeito e atalhos | Efeito/script externo suportado e comando global sem conflito; saída segura quando falha |
| Bloqueio e login (ambiente dedicado; investigação inicial somente leitura) | Investigar mecanismo suportado para QML próprio sem plasmashell, autenticação mantida e fallback seguro; avaliar gerenciador de login existente/SDDM e greetd somente se necessário |
| Monitores e escala | Uma saída, depois duas quando possível, troca de principal/escala e remoção sem janela inacessível |
| Portais | Identificar backends reais e confirmar caminho para abertura de arquivos e captura consentida; não prometer portal inexistente |

Essas provas não precisam de visual final, apenas demonstrar as capacidades. Se uma falhar, não improvisar fork, API privada ou autenticação falsa. Registrar versão, log sanitizado, alternativas e impacto; aguardar decisão. Qualquer prova que não possa rodar de forma segura na janela aninhada ou em ambiente dedicado deve ser marcada pendente, não aprovada.

## Etapa 2 — Foundation

CMake com módulo Orla, fontes nativas equivalentes, tokens, componentes comuns, tema claro/escuro, alto contraste e movimento reduzido. Corrigir divergências em Theme e validar navegação acessível. Estrutura de adaptadores e testes.

Aceite: compilar sem erros, lint, testes de lógica/QML e capturas da amostra nos estados relevantes, texto 85/100/135%. Não copiar arquivos de fonte web sem validar compatibilidade e licença.

## Etapa 3 — Primeira sessão Orla

Wallpaper, três ilhas, dock, relógio, launcher básico, lista de janelas reais, seletor de estilos. Entrar numa sessão Orla de desenvolvimento na janela KWin aninhada, sem instalar por cima de KDE/GNOME. Preferir infraestrutura estável a efeitos complexos ainda não prontos.

Aceite: 6 estilos são selecionáveis, abrir/minimizar/restaurar/fechar aplicativos externos reais, encaixe respeita zona útil, instância aninhada funciona sem plasmashell dentro dela, reinício de shell não termina aplicativos nem corrompe preferências. Sessão aninhada explicitamente experimental, sem alegar bloqueio real; host mantém proteção.

## Etapa 4 — Configurações e janelas

Configurações de aparência, temas, vidro, fonte, dock, barra, atalhos e estilos; janela decorada pelo plugin próprio quando suportado; encaixes, visão geral e áreas de trabalho.

Aceite: comparar 03, 09, 10–11, 17–23; verificar app Qt/GTK/XWayland, 10 janelas, prévia correta, atalhos sem conflito, foco de teclado, telas 1280×800 e 2560×1080. Aplicativos externos mantêm decorações internas próprias.

## Etapa 5 — Painéis e serviços reais

Painel rápido, calendário/avisos, medidores, rede, Bluetooth, áudio, permissões, energia e monitores. Reutilizar serviços existentes com interfaces mantidas; implementações desacopladas e dados reais. Integrar equalizador e MPRIS quando aplicável.

Aceite: ações verificadas com serviços simulados em desenvolvimento; testes reais aprovados e seguros em ambiente adequado, com dispositivos disponíveis; estado indisponível e recuperação para ausência/desconexão/erro. Comparar 05–07 e 12–16, sem simular sucesso de operação.

## Etapa 6 — Sessão completa, login, bloqueio e portais

Implementar o caminho aprovado na etapa 1; serviço de notificações, autenticação, consentimento de portais e recuperação em caso de falha. Não trocar gerenciador de login da máquina de trabalho.

Aceite: testes em ambiente dedicado da documentação de segurança; se indisponível, etapa de autenticação real bloqueada; capturas 01, 02 e 04 com dados de teste, sem expor dados reais; backend de captura verifica consentimento e revogação; sessão lado a lado com existente e sem conflito de serviços.

## Etapa 7 — Aplicativos próprios

Implementar os nove aplicativos conforme docs/aplicativos.md. Configurações já terá base na etapa 4 e será completada aqui; Arquivos é a próxima prioridade. Um aplicativo por vez. Não implementar navegador nem terminal. Aplicativos de terceiros são instalados pelo usuário ou empacotados como opções, nunca substituídos por simulação.

Aceite: capturas 24, 26–31, 33 e 10–17, estados vazios/erro, persistência, acessibilidade, integração real e risco de perda de dados testado. Capturas 25/32 não entram nessa lista.

## Etapa 8 — Distribuição e qualidade

PKGBUILDs, sessão ao lado dos ambientes existentes, CI, dependências, migração de preferências, atualização e desinstalação. Monitorar compatibilidade KWin/Qt, testar upgrade completo em instalação de teste recuperável, falha de tema/efeito e rollback. Licenças e procedência confirmadas.

Aceite: instalar em CachyOS limpo, entrar, sair, atualizar e desinstalar Orla mantendo sessão alternativa e dados do usuário, regressão visual e funcional verificada. Não declarar estabilidade para qualquer hardware sem testes.

## Mensagem inicial para Claude Code

> Leia README.md, CLAUDE.md e todos os arquivos de docs/. O design do protótipo v2 foi aprovado e está congelado; preserve integralmente sua aparência, com as exceções explícitas de segurança e de escopo. A arquitetura usa KWin sem modificações, Wayland, Qt 6/QML e C++, com LayerShellQt e infraestrutura não visual madura. Não use Plasma Shell nem elementos visuais de KDE. Nove aplicativos próprios; navegador e terminal apenas externos. Confira versões, protocolos, dependências e estado da máquina e da sessão Wayland anfitriã por comandos somente leitura. Mostre o plano da etapa 1, riscos e critérios de aceite; após minha aprovação, use tools/run-nested.sh para abrir primeiro uma janela básica de KWin aninhado, documente o resultado e teste encerramento. Não instale, escreva código de produto ou altere configurações sem autorização. Siga docs/engenharia-e-testes.md para toda implementação.
