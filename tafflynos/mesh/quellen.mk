# Welche Dateien von MeshCore und rweather/Crypto der Repeater braucht
MESHCORE_CPP = src/Dispatcher.cpp src/Identity.cpp src/Mesh.cpp src/Packet.cpp src/Utils.cpp examples/simple_repeater/MyMesh.cpp \
	$(addprefix src/helpers/,AdvertDataHelpers.cpp ClientACL.cpp CommonCLI.cpp CommonGpsPrefs.cpp CommonRadioPrefs.cpp ConfigSerializer.cpp \
	DynamicConfigSerializer.cpp IdentityStore.cpp RegionMap.cpp StaticPoolPacketManager.cpp TransportKeyStore.cpp TxtDataHelpers.cpp)
MESHCORE_C = $(addprefix lib/ed25519/,add_scalar.c fe.c ge.c key_exchange.c keypair.c sc.c sha512.c sign.c verify.c)
CRYPTO_CPP = AES128.cpp AESCommon.cpp BigNumberUtil.cpp BlockCipher.cpp Crypto.cpp Curve25519.cpp Ed25519.cpp Hash.cpp SHA256.cpp SHA512.cpp
