# Aplicativos

**Nove aplicativos nativos do Orla** serão desenvolvidos em C++ e QML. A interface e a linguagem visual são próprias; motores consolidados, bibliotecas de infraestrutura e serviços existentes são permitidos. O navegador e o terminal estão explicitamente fora de escopo.

O protótipo e as 33 capturas continuam completos como referência histórica, sem alterações de layout. `dados/native-profile.json` é a lista autorizada de aplicativos que devem ser implementados.

| Aplicativo nativo | Design / captura | Escopo real | Infraestrutura sugerida |
|---|---|---|---|
| Configurações | `Ajustes.dc.html` 10–17 | Preferências, personalização, estado real de serviços e aplicações padrão | QtDBus, adaptadores de serviços |
| Arquivos | `Arquivos.dc.html` 24 | Pastas reais, lixeira freedesktop, cópia/movimentação, dispositivos, busca, arrastar entre janelas, conflitos | Qt Core, UDisks2; KIO Core/serviços sem UI se justificado, sem Dolphin |
| Avisos | `Avisos.dc.html` 33 | Histórico, ações, filtros e preferências do servidor de notificações | D-Bus |
| Notas | `Notas.dc.html` 26 | Editar .txt/.md UTF-8, localizar/substituir, salvar com segurança | QTextDocument, QSaveFile |
| Calculadora | `Calculadora.dc.html` 31 | Modos padrão/científico, histórico, erros de domínio e precisão | Analisador matemático seguro; não usar eval |
| Relógio | `Relogio.dc.html` 30 | Hora mundial, cronômetro, temporizador e alerta após fechar a janela | Serviço de temporização da sessão e persistência |
| Calendário | `Calendario.dc.html` 29 | Eventos locais, lembretes, datas e feriados corretos | Biblioteca iCalendar consolidada, fuso horário |
| Galeria | `Galeria.dc.html` 27 | Arquivos reais, miniaturas em segundo plano, girar, apresentação e papel de parede | Leitores Qt de imagem |
| Mídia | `Midia.dc.html` 28 | Biblioteca de áudio/vídeo, fila, reprodução, volume e MPRIS | Qt Multimedia, PipeWire |

Ordem de implementação: Configurações (mínimo já na base do shell), Arquivos, Avisos, Notas, Calculadora, Relógio, Calendário, Galeria e Mídia. O escopo de cada aplicativo deve ser implementado e testado incrementalmente.

## Aplicativos externos: navegador e terminal

- **Navegador:** Firefox como primeira opção proposta. Respeitar o navegador efetivamente padrão, selecionável pelo usuário, utilizando mecanismos do sistema e desktop entry.
- **Terminal:** Alacritty como primeira opção proposta, leve e independente de um ambiente completo; confirmar disponibilidade e permitir troca por outro terminal instalado.
- Manter os slots originais `browser` e `terminal`, a posição e os ícones genéricos da dock (e do lançador/atalhos). Rótulos e acessibilidade identificam o aplicativo real, inclusive se houver alternativa escolhida.
- Descobrir o desktop ID real instalado; candidatos são apenas sugestões. Lançar por mecanismo seguro de aplicativos XDG, sem concatenar entradas em comandos de shell.
- Associar janelas pelo identificador real (app_id/desktop entry; XWayland pode exigir mapeamento de WM_CLASS), não pelo título.
- Se ausente, exibir indisponibilidade e oferecer escolha de aplicativo instalado, nunca botão fictício ou instalação silenciosa.
- `Navegador.dc.html`, `Terminal.dc.html` e capturas 25/32 ficam apenas como história do protótipo. **Não criar executáveis Orla Browser/Terminal, implementação de Chromium, Qt WebEngine, terminal PTY ou emulação própria.**
- Conteúdo interno ou decorações CSD de terceiros podem diferir do visual Orla. A meta de fidelidade exata aplica-se ao shell e aplicativos próprios.

## Regras comuns

- Um executável e um desktop entry por aplicativo nativo; vincular ícones/tipos de arquivo somente quando suportados de verdade.
- Tamanho inicial/mínimo a partir de `dados/aplicativos.json` apenas para os nove IDs nativos.
- Preferências via serviço da sessão, em namespace próprio, com versão de schema. Tema, destaque, texto e movimento consistentes em todas as aplicações.
- Reabrir janela existente quando o aplicativo for instância única; comportamento multi-janela conforme especificação.
- Trabalho pesado fora da thread da UI, com cancelamento, progresso, erros claros e limites de recursos.
- Uso apenas pelo teclado, escala, tema claro/escuro, acessibilidade e testes de regressão obrigatórios.

## Proteção de dados

- Arquivos: lixeira em vez de apagar diretamente; confirmar exclusão definitiva; não seguir symlinks indiscriminadamente; tratar disco cheio, permissões, conflitos, removíveis e cópia dentro da própria árvore. Em cópias entre volumes, verificar êxito antes de remover origem; não sobrescrever sem decisão.
- Notas: salvamento atômico, recuperação e aviso de alteração externa.
- Calendário e Relógio: não duplicar lembretes após reinício, usar fuso local e mudanças de horário.
- Mídia/Galeria: arquivos corrompidos e metadados são entrada não confiável; limitar decodificação e usar bibliotecas mantidas.
- Configurações: validar valores, não executar comandos arbitrários e não registrar segredos.
- Avisos: separar histórico por usuário, obedecer privacidade do bloqueio e limitar dados sensíveis nos logs.
