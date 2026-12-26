PORTNAME=	mahina
DISTVERSIONPREFIX=	v
DISTVERSION=	0.45.32
CATEGORIES=	x11-toolkits

MAINTAINER=	maintainer@freesbee.dev
COMMENT=	QML component library for Qt 6 desktop applications
WWW=		https://github.com/ajunior/mahina

LICENSE=	MIT
LICENSE_FILE=	${WRKSRC}/LICENSE

USES=		cmake compiler:c++17-lang gl qt:6
USE_GITHUB=	yes
GH_ACCOUNT=	ajunior
USE_GL=		gl opengl
USE_QT=		base declarative

CMAKE_ON=	MAHINA_EXTRAS MAHINA_INSTALL MAHINA_SHARED
CMAKE_OFF=	MAHINA_EXAMPLE

PLIST_SUB=	SOVERSION=${DISTVERSION:R} \
		VERSION=${DISTVERSION}

.include <bsd.port.mk>
