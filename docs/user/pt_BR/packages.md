# Pacotes

O Pacotes encontra, instala e remove programas do repositório do FreeBSD, os
mesmos pacotes que o comando `pkg` instala.

## Encontrar aplicativos

- **Descobrir** mostra aplicativos populares, por tipo: navegadores, escritório,
  gráficos, áudio e vídeo, e mais.
- O campo de **busca** procura em todos os pacotes do repositório, cerca de
  35.000, pelo nome e pela descrição.
- **Instalados** lista os aplicativos do computador. Escolha **Todos os Pacotes**
  para ver tudo o que você instalou, não só aplicativos (os pacotes instalados só
  porque outro precisa deles ficam de fora).

Clique num aplicativo ou pacote para ver a página dele: o que é, a versão, o tamanho,
a licença e o site.

## Instalar e remover

Clique em **Obter** no Descobrir, ou em **Instalar** na página de um pacote. O
Pacotes mostra o que será instalado (muitas vezes, alguns pacotes a mais que o
aplicativo precisa) e quanto será baixado, e então pede sua senha. O progresso
aparece na página do pacote. Quando termina, **Abrir** inicia o aplicativo; ele
também fica em Aplicativos, na barra inferior.

**Remover…** na página de um pacote instalado mostra o que vai sair: os
pacotes que dependem dele também são removidos. Antes de remover, o Freesbee
salva uma cópia do sistema como ambiente de boot, como faz nas atualizações,
para você poder voltar em [Configurações](settings.md) → Atualizações (veja
[Atualizações e ambientes de boot](topics/updates.md)).

O Pacotes nunca remove o próprio FreeBSD, o `pkg` ou o Freesbee: ele avisa e
para, mesmo quando outro pacote que você remove os levaria junto.

## Atualizações

As atualizações dos pacotes instalados ficam em Configurações → Atualizações.
**Atualizações**, na barra lateral, abre essa página, com o número de
atualizações esperando.

## Quando falta a lista

O Pacotes busca na lista de pacotes que o computador guarda. Se ela nunca foi
baixada, o Pacotes oferece **Baixar a Lista**. Depois disso, Configurações →
Atualizações a renova todo dia.
