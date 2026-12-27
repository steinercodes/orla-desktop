# Testes em máquina virtual

Aqui se prova o que não deve ser tentado no computador de quem desenvolve: instalar o pacote, entrar com senha, bloquear, suspender, desligar, discos, redes e contas (SPEC 0037). Dentro da máquina tudo é real. Fora dela, nada muda.

A verificação completa (`tools/check.sh`) não inclui estes testes, porque eles precisam de um disco de 16 GB que não faz parte do repositório.

## O que a máquina alcança do computador

- Só arquivos dentro de `build/vm` e uma pasta temporária por execução.
- Nenhuma pasta pessoal, barramento, disco ou dispositivo USB. Nenhum privilégio: basta o acesso comum a `/dev/kvm`.
- A rede dela só sai. Ninguém de fora entra, a não ser o próprio teste, por uma porta local.
- As senhas das contas `pessoa` e `visita` estão em `configure.sh`. São inventadas e só valem lá dentro.

## Preparar

São necessários `qemu-system-x86` 10.2 ou mais novo, `arch-install-scripts`, `e2fsprogs`, `openssh`, `dosfstools` e `libarchive`. As partes do QEMU para a placa acelerada são baixadas para `build/vm/modules`, sem instalar.

```bash
tests/vm/make_disk.sh      # uma vez: baixa cerca de 1 GB e monta o disco
packages/build.sh          # o pacote a provar, em build/package
```

## Rodar

```bash
python3 tests/vm/test_vm.py                       # tudo
python3 tests/vm/test_vm.py LockTest SleepTest    # algumas classes
ORLA_PACKAGE=ARQUIVO python3 tests/vm/test_vm.py  # outro pacote
```

`RepositoryTest` segue, palavra por palavra, os comandos de `docs/instalar.md`, com um repositório e uma chave só dele. Precisa de um pacote feito com `packages/build.sh --clean`.

`PublishedTest` faz o mesmo com o que está publicado de verdade: o endereço do GitHub, a chave e a atualização completa do sistema. Só roda quando pedido, com `ORLA_PUBLISHED=1`.

Cada classe liga uma máquina própria, com 4 GB de memória. Duas ou três podem rodar ao mesmo tempo, em terminais diferentes. O que uma máquina escreve no disco é descartado no fim. As imagens ficam em `build/vm-pictures`.

## Usar a máquina com as próprias mãos

```bash
python3 tests/vm/person.py                        # uma janela, com o Orla instalado
python3 tests/vm/person.py build/vm/meu.qcow2     # o mesmo, e guarda o que for feito
python3 tests/vm/machine.py                       # o sistema limpo, sem o Orla
```

As senhas aparecem no terminal. Num disco guardado, como `meu.qcow2`, valem as que foram escolhidas lá. Na tela de entrada, o Orla já vem escolhido; a engrenagem mostra também o GNOME. Fechar a janela desliga a máquina. O som dela sai nas caixas deste computador, e o microfone dele nunca chega a ela. `Ctrl+Alt+G` prende e solta o teclado, para que atalhos como `Super` cheguem ao Orla e não ao seu ambiente.

## Limites conhecidos

- A placa `virtio-vga-gl` perde as imagens na suspensão. Os testes de suspensão usam `VGA`, sem aceleração.
- Depois de uma suspensão, o QEMU não entrega mais o botão de energia.
- O sensor da tampa, o brilho, os rádios de verdade e a placa NVIDIA não existem aqui. O Wi-Fi é um par de rádios simulados pelo kernel (`mac80211_hwsim`).
