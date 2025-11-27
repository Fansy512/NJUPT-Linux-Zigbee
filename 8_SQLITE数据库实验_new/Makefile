CC = /home/xuelitec/linux/src/linuxsdk-xuelitec/buildroot/output/rockchip_rk3399/host/bin/aarch64-buildroot-linux-gnu-gcc     
IFLAGS = -I /home/xuelitec/linux/src/linuxsdk-xuelitec/buildroot/output/rockchip_rk3399/build/sqlite-3210000
LFLAGS = -L /home/xuelitec/linux/src/linuxsdk-xuelitec/buildroot/output/rockchip_rk3399/build/sqlite-3210000/.libs

zigbeetem_sqlite: zigbeetem_sqlite.c
	$(CC) zigbeetem_sqlite.c -o zigbeetem_sqlite $(IFLAGS) $(LFLAGS) -lsqlite3

clean:
	rm -rf zigbeetem_sqlite
