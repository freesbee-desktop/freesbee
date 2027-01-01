# Atualizações e ambientes de boot

As atualizações corrigem problemas e mantêm o FreeBSD e os seus aplicativos seguros.
(Para instalar aplicativos novos, veja [Pacotes](../packages.md).) O Freesbee procura
atualizações uma vez por dia, e as configurações rápidas da barra superior
mostram quantas há. Quando ele encontra novas, uma notificação avisa você.

## Instalar atualizações

Abra [Configurações](../settings.md) → Atualizações. A página lista o que vai
mudar; clique em **Instalar** e digite sua senha. Os pacotes aparecem à medida
que são instalados. Quando o próprio FreeBSD foi atualizado, reinicie o
computador para usá-lo.

Você pode fechar as Configurações durante a instalação: ela continua, e
quando termina uma notificação avisa, com o nome do ambiente de boot guardado
antes (abaixo).

Para não procurar todo dia, desative **Verificar automaticamente**. Você ainda
pode procurar manualmente.

## Ambientes de boot: voltar atrás

Antes de instalar, o Freesbee guarda uma cópia do sistema como estava,
chamada **ambiente de boot**, com a data no nome
(`freesbee-2026-12-25-1030`). Se o computador não funcionar bem depois de uma
atualização, volte atrás:

1. Abra Configurações → Atualizações e encontre, em **Ambientes de Boot**, o
   de antes da atualização.
2. Clique em **Usar no Próximo Boot** e reinicie.

Enquanto o computador roda um ambiente de boot mais antigo, a barra superior
mostra o nome dele, como lembrete.

O Freesbee mantém os três últimos ambientes de boot dele e remove os mais
antigos. Ambientes de boot precisam do FreeBSD instalado em ZFS (o padrão do
instalador). Sem ZFS, as atualizações ainda são instaladas, mas não há cópia
para voltar.

No boot, o menu do carregador do FreeBSD também lista os ambientes de boot,
para quando a área de trabalho não iniciar.
