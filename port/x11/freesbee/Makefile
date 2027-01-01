PORTNAME=	freesbee
DISTVERSIONPREFIX=	v
DISTVERSION=	0.47.0
CATEGORIES=	x11 wayland

MAINTAINER=	maintainer@freesbee.dev
COMMENT=	Desktop environment made for FreeBSD
WWW=		https://freesbee.dev/

LICENSE=	BSD2CLAUSE
LICENSE_FILE=	${WRKSRC}/LICENSE

LIB_DEPENDS=	libLayerShellQtInterface.so:x11/plasma6-layer-shell-qt \
		libMahina.so:x11-toolkits/mahina \
		libvorbisfile.so:audio/libvorbis \
		libwayland-client.so:graphics/wayland
RUN_DEPENDS=	dconf:devel/dconf \
		foot:x11/foot \
		labwc:x11-wm/labwc \
		seatd:sysutils/seatd \
		xdg-open:devel/xdg-utils \
		xdg-user-dirs-update:devel/xdg-user-dirs \
		${LOCALBASE}/libexec/unix-selfauth-helper:security/unix-selfauth-helper \
		${LOCALBASE}/libexec/xdg-desktop-portal:deskutils/xdg-desktop-portal \
		${LOCALBASE}/libexec/xdg-desktop-portal-gtk:x11/xdg-desktop-portal-gtk \
		${LOCALBASE}/libexec/xdg-desktop-portal-wlr:x11/xdg-desktop-portal-wlr \
		${LOCALBASE}/share/fonts/dejavu/DejaVuSans.ttf:x11-fonts/dejavu \
		${LOCALBASE}/share/icons/Adwaita/index.theme:x11-themes/adwaita-icon-theme \
		${LOCALBASE}/share/themes/Adwaita-dark/gtk-3.0/gtk.css:x11-themes/gnome-themes-extra \
		${LOCALBASE}/share/icons/Bibata-Modern-Classic/index.theme:x11-themes/bibata-cursor-theme \
		${LOCALBASE}/share/sounds/freedesktop/index.theme:audio/freedesktop-sound-theme

USES=		cmake compiler:c++20-lang gl pkgconfig qt:6
USE_GITHUB=	yes
GH_ACCOUNT=	freesbee-desktop
USE_GL=		gl opengl
USE_QT=		base declarative svg:run tools:build wayland

CMAKE_ON=	FREESBEE_USE_SYSTEM_MAHINA
CMAKE_OFF=	FREESBEE_BUILD_EXAMPLES

PLIST_SUB=	SOVERSION=${DISTVERSION:R} \
		VERSION=${DISTVERSION}

.include <bsd.port.mk>
