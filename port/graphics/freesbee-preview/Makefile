PORTNAME=	freesbee-preview
DISTVERSIONPREFIX=	v
DISTVERSION=	0.45.0
PORTREVISION=	2
CATEGORIES=	graphics

MAINTAINER=	maintainer@freesbee.dev
COMMENT=	Image and PDF viewer for the Freesbee desktop
WWW=		https://github.com/freesbee-desktop/preview

LICENSE=	BSD2CLAUSE
LICENSE_FILE=	${WRKSRC}/LICENSE

# FreesbeeUI comes from an installed Freesbee (its CMake package). Before 1.0
# its soname follows Freesbee's minor version: bump PORTREVISION here with
# each Freesbee release.
BUILD_DEPENDS=	${LOCALBASE}/lib/cmake/FreesbeeUI/FreesbeeUIConfig.cmake:x11/freesbee
LIB_DEPENDS=	libMahina.so:x11-toolkits/mahina \
		libpoppler-qt6.so:graphics/poppler-qt6
RUN_DEPENDS=	${LOCALBASE}/lib/cmake/FreesbeeUI/FreesbeeUIConfig.cmake:x11/freesbee

USES=		cmake compiler:c++20-lang gl pkgconfig qt:6
USE_GITHUB=	yes
GH_ACCOUNT=	freesbee-desktop
GH_PROJECT=	preview
USE_GL=		gl opengl
USE_QT=		base declarative tools:build

# Nothing is downloaded while building: without FreesbeeUI's package the
# build stops instead of fetching freesbee.
CMAKE_ON=	FETCHCONTENT_FULLY_DISCONNECTED
CMAKE_OFF=	BUILD_TESTING

.include <bsd.port.mk>
