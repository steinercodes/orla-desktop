# SPEC 0041 — Licença e repositório para outras pessoas

- Estado: preparada e verificada em 2026-12-26; a publicação aguarda o proprietário
- Data: 2026-12-26
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPECs 0035 e 0037
- ADRs relacionados: 0019, 0020

## Problema e objetivo

O proprietário perguntou como qualquer pessoa instalaria o Orla. O pacote da SPEC 0035 só servia a quem o montou: não tinha licença, a origem das imagens não estava registrada, ele era compilado para um processador e nada o assinava. Em 2026-12-26 o proprietário aceitou a GPL-3.0 ou posterior e informou que as imagens foram geradas por IA com o Claude Code.

## Escopo

1. **Licença** do projeto e origem das imagens registradas, no repositório e no pacote.
2. **Montagem limpa**: um pacote para qualquer x86-64, feito longe deste computador.
3. **Repositório assinado**, numa pasta pronta para um servidor.
4. **Guias** para quem instala e para quem publica.

**Fora do escopo:** publicar, criar contas ou a chave verdadeira, reescrever o histórico do projeto, AUR, montagem automática num serviço e pacotes para outras distribuições. Tudo isso depende do proprietário.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O repositório e o pacote dizem a licença, e todo recurso distribuído tem origem e licença registradas | `LICENSE`, `docs/recursos-e-licencas.md`, `ContentsTest` | Atendido |
| R2 | O que não pode ser distribuído (`design/support.js`) não está no pacote nem no arquivo de código-fonte | `ContentsTest`, conferência do arquivo | Atendido |
| R3 | `packages/build.sh --clean` monta sem o administrador, só com os repositórios oficiais do Arch, para qualquer x86-64, e o pacote não diz nada de quem o montou | Conferência do pacote | Atendido |
| R4 | `packages/repository.sh` assina pacotes e lista, recusa pacotes feitos fora do ambiente limpo e nunca troca um que já está lá | `RepositoryTest` | Atendido |
| R5 | Os comandos do guia, tal como escritos, instalam, atualizam, voltam e removem num sistema limpo | `RepositoryTest` | Atendido |
| R6 | Sem a chave aceita, ou com o pacote alterado no servidor, nada é instalado | `RepositoryTest` | Atendido |
| R7 | O aviso sobre o KWin só aparece quando o número da versão muda, e não a cada recompilação | `SystemTest.test_does_not_fit` | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Canal | Repositório próprio e assinado; AUR depois | ADR 0020 |
| Titular dos direitos | O texto da licença, sem um nome | O nome que fica público é escolha do proprietário |
| Ambiente limpo | `pacstrap` e `arch-chroot` num espaço de usuário próprio | É o que a máquina virtual já usa. As ferramentas do Arch para isso pedem o administrador |
| Biblioteca que o CachyOS otimiza | O pacote usa as do Arch, com as mesmas versões | Um pacote só para os dois |
| Guia | Quatro passos, com a conferência da chave | `curl … \| sudo sh` pediria confiança cega |

## Riscos, segurança e recuperação

- **A chave secreta** abre os computadores de quem confia nela. Os testes criam uma própria, que vale um dia e some com a pasta.
- **O histórico atual não pode ser publicado como está**: tem o e-mail do proprietário e o arquivo sem licença. O guia manda começar por uma exportação.
- **Voltar:** nada muda no computador. A pasta `build/clean` pode ser apagada.

## Evidências e limitações

**Pacote limpo.** 15 MB, 48 MB instalado, montado em cerca de 4 minutos depois que o ambiente existe. Feito com o KWin `6.8.4-3` do Arch, só com instruções do x86-64 básico, sem o nome nem as pastas de quem montou. O `namcap` só aponta a falta de `url` e de um mantenedor, que dependem da publicação.

**`tests/package`** com esse pacote: 9 testes, 8 aprovados e 1 não executado (`test_update_of_the_system` pede os pacotes de uma atualização pendente).

**Máquina virtual** com esse pacote, sobre o CachyOS com o KWin `6.8.4-3.1`: `RepositoryTest`, `InstallTest`, `SessionTest` e `LockTest`, 13 testes aprovados. O teste do guia usa `-Sy`, para não depender do tamanho da atualização do dia. Uma vez, à parte, foi repetido com `-Syu`, como está escrito no guia, com o sistema inteiro atualizado antes.

**Achados**

- O pacote comum guarda a pasta em que foi montado, com o nome da pessoa, e é compilado para o processador dela. O script do repositório o recusa.
- O aviso sobre o KWin aparecia a cada recompilação do mesmo número. Numa distribuição pública seria um alarme falso frequente.
- A máquina de teste não tinha espelho nem chaves do `pacman`. O teste agora os prepara.

**Limitações**

- Nada foi publicado. Não há endereço, chave verdadeira nem montagem automática.
- Nenhum computador físico, nem outra derivada do Arch, foi testado.
- Quando o Arch e o CachyOS têm KWin de números diferentes, o pacote só serve por inteiro a um deles.
