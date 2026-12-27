# Definição de pronto, compatibilidade e segurança

Nenhuma alegação de estabilidade ou de integração real vale sem evidência reproduzível na versão instalada. As simulações do protótipo e os componentes QML iniciais não são testes de sessão.

## Qualidade da implementação

As regras operacionais de clean code, specs, testes e CI em docs/engenharia-e-testes.md são obrigatórias para cada alteração. Não confundir lista de requisitos com testes já implementados.

- C++ moderno suportado pelo toolchain alvo; RAII, modelos tipados, ownership explícito, interfaces estreitas e comunicação assíncrona. QML com componentes pequenos, propriedades claras, sem regras de serviço em widgets.
- Centralizar tokens em Theme; rastrear valores ao CSS e dados originais. Traduções PT-BR, código, identificadores, comentários e logs técnicos em inglês. Não traduzir arquivos históricos do protótipo nem chaves de compatibilidade.
- Testar classes e modelos com Qt Test, estados da UI com Qt Quick Test, lint QML, formatação e análise estática. Testes de adaptadores simulados e testes reais separados, incluindo erro, indisponibilidade e timeout.
- Sem falhas silenciosas, sem controles fictícios e sem operações privilegiadas via shell. Logs sanitizados, mensagens claras e informações de versão.
- CMakePresets.json e comandos de build/teste documentados; builds Debug e Release. Dependências registradas com licença, versão alvo e propósito.

## Fidelidade e acessibilidade

- Referência 1440×900, escala 1. Comparação de imagens por estado equivalente, incluindo claro/escuro, seis estilos, vidro 62 e 0, hover, foco, erro e seleção. Conteúdo dinâmico como relógio pode ser estabilizado em fixtures.
- Design, referências e dados originais são congelados. Verificação em tools/validate-package.py. Não modificar screenshots para mascarar diferenças.
- Medir contraste em todos os estados, inclusive sobre wallpapers contrastantes; buscar WCAG AA (4,5:1 para texto comum, 3:1 para texto grande e componentes relevantes). Alvos de clique suficientes, foco visível e nomes acessíveis; área de interação pode crescer sem aumentar o desenho visível.
- Testar teclado sem mouse, escala tipográfica 85/100/135%, movimento reduzido, alto contraste e economia. Não depender exclusivamente de cor.
- Testar 1280×800, 1920×1080, ultrawide 2560×1080, 2560×1440, 4K e escalas 100/125/150/200% quando disponíveis. Wallpapers originais 2400×1500: preservar imagem e enquadramento; produzir versões de maior resolução/cortes específicos somente quando autorizado e com a mesma identidade, sem inventar aprovação.

## Compatibilidade e rolling release

- Inventário de versão do KWin, Qt, KDE Frameworks usados, protocolos Wayland, GPU, driver e tipo de sessão. Matriz com versão suportada, testada e pendente.
- A janela KWin aninhada usa o backend de renderização disponibilizado pela sessão anfitriã; verificar GPU, driver e renderizador. Testar RTX 4060 Ti, ultrawide e XWayland quando disponível. Não inferir desempenho de uma sessão DRM/KMS real a partir da janela aninhada; suspensão e aquisição de dispositivos exigem ambiente dedicado.
- Não bloquear componentes centrais de maneira incompatível com a rolling release; nunca fazer upgrade parcial. Testar upgrade completo em instalação de teste recuperável ou ambiente CI adequado antes de liberar um pacote; não atualizar o sistema de trabalho automaticamente.
- Tratar plugin KDecoration3 e efeitos/interfaces específicos como potencialmente dependentes de versão. Usar versões compatíveis e rebuild/testes diante de alterações ABI/API. Fail closed para interface restrita; desabilitar efeito problemático quando possível sem derrubar sessão.
- Pipeline CI de build, teste, dependências permitidas, simulações de estado, captura visual e teste de inicialização/saída de sessão, com casos de falha. Pacote deve degradar para componentes seguros quando recurso não existir; nunca mascarar erro com estado simulado.
- Critério de desempenho: registrar uso de RAM/CPU em repouso, latência de interação, frames perdidos e tempo de abertura, sem inventar metas numéricas sem baseline. O baseline dos quadros está na SPEC 0036, e `tests/shell/measure_frames.py` o repete. Testar sem e com vidro, modo economia e múltiplas janelas.

## Segurança e recuperação

- Desenvolver aninhado com diretórios de configuração e barramento de sessão próprios. Esse ambiente não isola D-Bus do sistema, discos nem credenciais. Por padrão, nenhum serviço de mutação do host é usado na janela aninhada. Operações reais de baixo risco exigem aprovação e plano de retorno; energia, discos, bloqueio, login e permissões globais devem ser testados em ambiente dedicado, ou permanecer pendentes.
- Login/bloqueio via mecanismo mantido/PAM; nenhuma senha fixa, desativação de autenticação, hash fictício, janela comum para bloqueio ou bypass. Nunca registrar segredo, passphrase, tokens ou conteúdo privado de notificações.
- Bloqueio por padrão após 15 min e ao suspender; só nome do aplicativo para avisos, agenda e mídia ocultas. Não manter tela desbloqueada porque uma música toca. Não liberar bloqueio se faltar serviço.
- Privilégio mínimo; permissões de portas/interfaces sensíveis limitadas ao cliente que precisa. Usar polkit e consenso de portais. Validar entrada, evitar shell injection, separar configurações por usuário e usar gravação atômica/migração com backup.
- Antes de cada mudança de sessão/greeter/mecanismo de autenticação, backup/snapshot recuperável em ambiente dedicado, plano de retorno, sessão alternativa e TTY conhecido. Não alterar a sessão corrente. Testar crash do shell (reiniciar sem matar compositor se possível), crash de efeito, decoração incompatível, ausência de rede, falha de login, logout, suspensão e reboot.
- Instalação como sessão adicional; não remover KDE/GNOME nem sobrescrever preferências. Testar desinstalação sem apagar dados pessoais. Alterações em /etc, /usr, gerenciador de login, serviços ou privilégios só após explicitar comandos, impacto e obter aprovação.
- Não distribuir recursos sem licença/procedência documentadas; consulte recursos-e-licencas.md.

## Checklist de aceite por etapa

1. Requisito e escopo aprovado; alteração visual justificada e registrada se houver exceção.
2. Build, lint, testes e verificações de integração relevantes com logs; testes pendentes explicitados.
3. Capturas comparadas; divergências técnicas/visuais listadas, não escondidas.
4. Registro de dependências, versões, risco, tratamento de erros e fallback.
5. Reproduzir em KWin aninhado e comprovar retorno seguro; para requisitos de sessão real, evidência em ambiente dedicado antes do release.
6. Documentação PT-BR atualizada e aceite do usuário antes de iniciar a etapa seguinte.
