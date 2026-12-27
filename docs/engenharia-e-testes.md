# Especificação de engenharia, qualidade e testes

Esta política é obrigatória para o Claude Code e qualquer desenvolvedor do Orla, desde a primeira prova técnica até o último aplicativo. Ela complementa a arquitetura e a qualidade/segurança. Não representa testes executados ou código nativo já existente.

## Especificação antes de implementar

Para cada feature, correção ou mudança arquitetural relevante, registrar em specs/ um documento pequeno usando specs/TEMPLATE.md. Definir problema, requisito, fora de escopo, referência visual, estados, interfaces/capacidades, riscos e critérios de aceite reproduzíveis. Identificar o que depende de versão de KWin/Qt e o que é comportamento esperado do produto.

- Decisão arquitetural relevante: registrar um ADR com contexto, alternativas, decisão, consequências, licença/dependências, estado e reversão.
- Não alterar design congelado sem autorização explícita. Registrar divergências e limitações técnicas.
- Planejar teste junto com cada requisito; escrever primeiro o teste de regressão quando corrigir bug reproduzível. Implementar em incrementos pequenos, sem refatorações fora do escopo.

## Clean code

- C++ e QML nativos, CMake, inglês integral no código novo e comentários; documentação e interface traduzível em português brasileiro.
- Nomes claros, responsabilidades pequenas, dependências explícitas, RAII e ownership claro; preferir tipos e value semantics apropriadas, interfaces de serviços injetáveis, modelos observáveis, evitar duplicação, números mágicos e acoplamento da UI ao D-Bus.
- Threads e event loop: não bloquear a thread da UI; trabalho pesado assíncrono, com cancelamento, timeouts e tratamento de erros. Testar mudanças rápidas de estado, sinais e destruição de objetos.
- APIs públicas/estáveis antes de APIs privadas; abstrair integração com KWin e serviços, evitando dependência rígida de implementação. Não abstrair prematuramente ou criar frameworks paralelos sem necessidade.
- Validação nas fronteiras, mínimo privilégio, dados/credenciais ausentes dos logs, gravações atômicas quando apropriado, fallback seguro. Não usar hacks para fazer testes passarem, não desabilitar checks, não esconder warnings.
- Formatação consistente com clang-format e ferramenta QML compatível, análise estática com clang-tidy quando disponível, qmllint e nível de warnings adequado. Sanitizers em builds de teste compatíveis; não confundir ferramenta indisponível com aprovação. Documentar exceções localizadas.

## Estratégia de testes

| Categoria | Exigência |
|---|---|
| Unitários | Qt Test/CTest: modelos, parsers, persistência, cálculos de layout, estado dos serviços, validação e erros |
| QML | Qt Quick Test: estados, controles, eventos, foco, acessibilidade, escalas e movimento reduzido |
| Contratos/adaptadores | Testar casos de sucesso, falha, timeout, indisponibilidade, permissões e reconexão, com mocks determinísticos |
| Integração gráfica | KWin aninhado real: superfícies, área útil, janelas, efeitos, monitor, foco, recursos e encerramento. Não usar mocks para declarar integração real aprovada |
| Regressão visual | Capturas comparadas com referência congelada em 1440×900; cenários claro/escuro, 6 estilos, vidro e sólido; permitir diferenças só para conteúdo dinâmico e exceções autorizadas |
| End-to-end | Fluxos reais de uso do shell e aplicativos; sessão gráfica, login/bloqueio real e operações de sistema em ambiente dedicado quando exigido |
| Segurança e robustez | Dados inválidos, erros de I/O, symlinks, arquivos corrompidos, nomes ilícitos, acesso negado, falha de compositor/serviço, recuperação |
| Desempenho | Baseline medido, ausência de regressões relevantes e perfil sob carga; justificar orçamento por componente |

Não exigir teste artificial para linha trivial ou documento, mas toda lógica nova ou modificada deve ter cobertura comportamental significativa, e qualquer exceção deve ser explicada na entrega. Não estipular 100% de cobertura de linhas como substituto da qualidade. Medir cobertura quando ferramentas estiverem disponíveis, proteger caminhos críticos e não reduzir cobertura de lógica nova sem justificativa aprovada.

## Build, verificação e CI

Quando o esqueleto CMake existir, documentar presets Debug/Release, configuração, build e teste. Usar CTest para reunir Qt Test/Qt Quick Test, testes de scripts e smoke tests; manter testes determinísticos e rápidos localmente, testes gráficos separados por label. Exemplo conceitual, só executar quando os presets e targets existirem:

- cmake --preset dev
- cmake --build --preset dev
- ctest --preset dev --output-on-failure
- clang-format / clang-tidy / qmllint conforme configuração do projeto
- python3 tools/validate-package.py
- bash -n tools/run-nested.sh
- python3 tools/test_run_nested.py (teste do inicializador com comandos falsos)

CI local e, quando houver repositório remoto autorizado, pipeline de build, lint, testes, verificação de dependências, integridade visual, sanitizers e integração de compositor em runner compatível. Nenhum commit/push/publicação sem autorização. Não criar arquivo de CI que passe silenciosamente sem executar os testes previstos.

## Definition of Done de cada mudança

- [ ] Spec e critérios de aceite documentados ou alteração pequena justificada.
- [ ] Escopo preservado; dependências justificadas; código limpo e revisado.
- [ ] Build e lint relevantes executados, resultados registrados.
- [ ] Testes escritos/atualizados e executados, incluindo regressão e falhas aplicáveis.
- [ ] Integração real testada quando for condição de aceite; se pendente, alteração não é considerada pronta para release.
- [ ] Fidelidade visual e acessibilidade verificadas quando houver UI.
- [ ] Sem falhas conhecidas ocultadas, sem segredos, sem mocks no produto final.
- [ ] Documentação PT-BR, evidências, limitações e rollback atualizados.
- [ ] Usuário aceita a etapa antes de avançar.

Relatar comandos, resultado, versão do ambiente e testes pendentes. Se uma ferramenta não existir ou o teste for perigoso para o host, escrever "não executado" e o motivo, nunca "passou".
