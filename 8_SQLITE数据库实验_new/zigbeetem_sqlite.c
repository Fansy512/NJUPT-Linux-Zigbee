# include <stdio.h>
# include <stdlib.h>
# include <termio.h>
# include <unistd.h>
# include <fcntl.h>
# include <getopt.h>
# include <time.h>
# include <errno.h>
# include <string.h>
# include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

# include <sqlite3.h>

// WiFi传输配置
#define PC_IP "192.168.105.4"  // PC的IP地址
#define PC_PORT 8888           // 服务器端口

unsigned char Address[5];
unsigned char newid[10];

const char *DeviceName = "/dev/ttyUSB2";

static int callback(void* NotUsed, int argc, char** argv, char** azColName)
{
    int i;
    for (i = 0; i < argc; i++) {
        printf("%s = %s\n", azColName[i], argv[i] ? argv[i] : "NULL");
    }
    printf("\n");
    return 0;
}

static void Error(const char *Msg)
{
    fprintf (stderr, "%s\n", Msg);
    fprintf (stderr, "strerror() is %s\n", strerror(errno));
    exit(1);
}
static void Warning(const char *Msg)
{
    fprintf (stderr, "Warning: %s\n", Msg);
}

static int SerialSpeed(const char *SpeedString)
{
    int SpeedNumber = atoi(SpeedString);
#   define TestSpeed(Speed) if (SpeedNumber == Speed) return B##Speed
    TestSpeed(1200);
    TestSpeed(2400);
    TestSpeed(4800);
    TestSpeed(9600);
    TestSpeed(19200);
    TestSpeed(38400);
    TestSpeed(57600);
    TestSpeed(115200);
    TestSpeed(230400);
    Error("Bad speed");
    return -1;
}

static void PrintUsage(void)
{
    fprintf(stderr, "comtest - interactive program of comm port\n");
    fprintf(stderr, "press [ESC] 3 times to quit\n\n");

    fprintf(stderr, "Usage: comtest [-d device] [-t tty] [-s speed] [-7] [-c] [-x] [-o] [-h]\n");
    fprintf(stderr, "         -7 7 bit\n");
    fprintf(stderr, "         -x hex mode\n");
    fprintf(stderr, "         -o output to stdout too\n");
    fprintf(stderr, "         -c stdout output use color\n");
    fprintf(stderr, "         -h print this help\n");
    exit(-1);
}

static inline void WaitFdWriteable(int Fd)
{
    fd_set WriteSetFD;
    FD_ZERO(&WriteSetFD);
    FD_SET(Fd, &WriteSetFD);
    if (select(Fd + 1, NULL, &WriteSetFD, NULL, NULL) < 0) {
        Error(strerror(errno));
    }
}

//------------------------------------- read datas from zigbee --------------------------------------------
// succese return 1
// error   return 0
int read_zigbee_datas(int fd, char *rcv_buf)
{
    int retval;
    fd_set rfds;

    int ret,pos,count;

    pos = 0;
    ret = 0;
    count = 0;

    while (1) {
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);

        retval = select(fd+1, &rfds, NULL, NULL, NULL);

        if (retval == -1) {
            perror("select()");
            break;
        } else if (retval) {
            ret = read(fd, rcv_buf+pos, 2048);

            pos += ret;

            if(pos >4) {
                if(pos >= rcv_buf[3]+5) {

                    break;
                }
            }
        } else {
            printf("No data\n");
            break;
        }
    }

    return pos;
}

int read_zigbee_temhum(int fd, char *rcv_buf)
{
    int retval;
    fd_set rfds;

    int ret,pos,count;

    pos = 0;
    ret = 0;
    count = 0;

    while (1) {
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);

        retval = select(fd+1, &rfds, NULL, NULL, NULL);

        if (retval == -1) {
            perror("select()");
            break;
        } else if (retval) {
            ret = read(fd, rcv_buf+pos, 2048);

            pos += ret;

            if(pos >=46) {
                break;
            }
        } else {
            printf("No data\n");
            break;
        }
    }
    return pos;
}

void  startzigbee(int fd)
{
    char buftozigbee[100];
    unsigned char bufrxcom[100];
    int  count;

    buftozigbee[0]= 0xFE;
    buftozigbee[1]= 0x0A;
    buftozigbee[2]= 0x18;
    buftozigbee[3]= 0x00;
    buftozigbee[4]= 0x12;
    buftozigbee[5]= '\0';

    WaitFdWriteable(fd);
    if (write(fd, &buftozigbee[0], 5) < 0) {
        Error(strerror(errno));
    }

    count = read_zigbee_datas(fd,bufrxcom);

    //FE 1A 18 01 01 02

    if((bufrxcom[0]==0xFE)&&(bufrxcom[1]==0x1A)&&(bufrxcom[2]==0x18)) {
        printf("Successful startup\n");
    } else {
        printf("Failed to start\n");
    }
}

int read_and_wirte_temhum(int fd)
{
	char crc=0,i;
	unsigned char buftozigbee[100];
	unsigned char buftozigbee1[20];
	unsigned char bufrxcom[100];
	unsigned char temp[100];
	int rxcount=0;
	unsigned char temhum[3];
	unsigned int *ptemhum;
	int  result = 0;
	unsigned char fresult1=0;  
	unsigned char fresult2=0; 
	unsigned char fresult3=0; 

	crc = 0;

	buftozigbee[0] =  0x26;
	buftozigbee[1] =  0x52; //RGA
	buftozigbee[2] =  0x47;
	buftozigbee[3] =  0x41;

	buftozigbee[4] =  newid[0];
	buftozigbee[5] =  newid[1];
	buftozigbee[6] =  newid[2];
	buftozigbee[7] =  newid[3];
	buftozigbee[8] =  newid[4];
	buftozigbee[9] =  newid[5];
	buftozigbee[10] = newid[6];
	buftozigbee[11] = newid[7];

	buftozigbee[12] = Address[0];
	buftozigbee[13] = Address[1];	
	   
    buftozigbee[14] = 0x30;
	buftozigbee[15] = 0x30;

	buftozigbee[16] = 0x30; 
	buftozigbee[17] = 0x30;
	buftozigbee[18] = 0x30;
	buftozigbee[19] = 0x30;
	buftozigbee[20] = 0x30;
	buftozigbee[21] = 0x30;
	buftozigbee[22] = 0x30;
	buftozigbee[23] = 0x30;
	buftozigbee[24] = 0x30;
	buftozigbee[25] = 0x30;
	buftozigbee[26] = 0x30;
	buftozigbee[27] = 0x30;
	buftozigbee[28] = 0x30;
	buftozigbee[29] = 0x30;


	buftozigbee[30] = 0x30;
	buftozigbee[31] = 0x2A;


	buftozigbee1[0]= 0xFE;
	buftozigbee1[1]= 0x01;
	buftozigbee1[2]= 0xA0;
	buftozigbee1[3]= 35;
	buftozigbee1[4]= 0x00;

	buftozigbee1[5]= *(buftozigbee+13);
	buftozigbee1[6]= *(buftozigbee+12);
	buftozigbee1[7]='\0';

	read(fd, bufrxcom, 2048);

	for(i=1;i<7;i++)
	{
	    crc ^= buftozigbee1[i];
	}

	WaitFdWriteable(fd);
	if (write(fd, &buftozigbee1[0], 7) < 0) {
	    Error(strerror(errno));
	}        

	for(i=0;i<32;i++)
	{
	    crc ^= buftozigbee[i];
	}
	buftozigbee[32] = crc;

	WaitFdWriteable(fd);
	if (write(fd, &buftozigbee[0], 33) < 0) {
	    Error(strerror(errno));
	}
      
	rxcount = read_zigbee_temhum(fd,bufrxcom);
	
	fresult1 = bufrxcom[27];
	fresult2 = bufrxcom[28];
	fresult3 = bufrxcom[29];
	result = (fresult1 - '0') * 100 + (fresult2 - '0') * 10 + (fresult3 - '0');
	printf("num:%d\n",result);
	return (result);
}

// WiFi传输相关函数
int connect_to_pc()
{
    int sockfd;
    struct sockaddr_in serv_addr;
    struct hostent *server;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        Warning("ERROR opening socket");
        return -1;
    }

    server = gethostbyname(PC_IP);
    if (server == NULL) {
        Warning("ERROR, no such host");
        close(sockfd);
        return -1;
    }

    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(PC_PORT);

    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        Warning("Failed to connect to PC");
        close(sockfd);
        return -1;
    }
    printf("Connected to PC server successfully\n");
    return sockfd;
}

void send_data_to_pc(int sockfd, sqlite3 *db)
{
    if (sockfd < 0 || db == NULL) return;

    sqlite3_stmt *stmt;
    const char *sql = "SELECT Gas, CreatedTime FROM Gas WHERE ID = (SELECT MAX(ID) FROM Gas);";
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        Warning("Failed to prepare SQL statement");
        return;
    }

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        int gas = sqlite3_column_int(stmt, 0);
        const unsigned char *time = sqlite3_column_text(stmt, 1);
        
        char send_buf[256];
        snprintf(send_buf, sizeof(send_buf), 
                 "{\"Gas\":%d, \"Time\":\"%s\"}\n", 
                 gas, time);

        int len = strlen(send_buf);
        int n = write(sockfd, send_buf, len);
        if (n < 0) {
            Warning("ERROR writing to socket");
        } else {
            printf("Sent to PC: %s", send_buf);
        }
    } else {
        Warning("No data found in database");
    }

    sqlite3_finalize(stmt);
}

int main(int argc, char **argv)
{
    int CommFd;

    struct termios TtyAttr;
    struct termios BackupTtyAttr;

    int DeviceSpeed = B38400;
    int TtySpeed = B115200;
    int ByteBits = CS8;
    int OutputHex = 0;
    int OutputToStdout = 0;
    int UseColor = 0;
    int  tocomFd;
    unsigned char buftozigbee[100];
    unsigned char buftozigbee1[20];
    unsigned char bufrxcom[100];
    char i,j,crc;
    int flag_select_func;
    unsigned char temp[100];


    sqlite3* db;

    char* zErrMsg = 0;
    int rc;

    char* sql;
    char update[1024];

    opterr = 0;
    for (;;) {
        int c = getopt(argc, argv, "d:s:t:7xoch");
        if (c == -1)
            break;
        switch(c) {
        case 'd':
            DeviceName = optarg;
            break;
        case 's':
            if (optarg[0] == 'd') {
                DeviceSpeed = SerialSpeed(optarg + 1);
            } else if (optarg[0] == 't') {
                TtySpeed = SerialSpeed(optarg + 1);
            } else
                TtySpeed = DeviceSpeed = SerialSpeed(optarg);
            break;
        case 'o':
            OutputToStdout = 1;
            break;
        case '7':
            ByteBits = CS7;
            break;
        case 'x':
            OutputHex = 1;
            break;
        case 'c':
            UseColor = 1;
            break;
        case '?':
        case 'h':
        default:
            PrintUsage();
        }
    }
    if (optind != argc)
        PrintUsage();

    CommFd = open(DeviceName, O_RDWR, 0);
    if (CommFd < 0)
        Error("Unable to open device");
    if (fcntl(CommFd, F_SETFL, O_NONBLOCK) < 0)
        Error("Unable set to NONBLOCK mode");
        
    memset(&TtyAttr, 0, sizeof(struct termios));
    TtyAttr.c_iflag = IGNPAR;
    TtyAttr.c_cflag = DeviceSpeed | HUPCL | ByteBits | CREAD | CLOCAL;

    TtyAttr.c_cc[VMIN] = 1;

    if (tcsetattr(CommFd, TCSANOW, &TtyAttr) < 0)
        Warning("Unable to set comm port");

    startzigbee(CommFd);//到这里为止确保实验箱上的zigbee父节点正常启动

    for (;;) {
        printf ("Waiting for ZIGBEE node to join \n");
        read_zigbee_datas(CommFd,bufrxcom);

        if((bufrxcom[0]==0xFE)&&(bufrxcom[1]==0x01)&&(bufrxcom[2]==0xA1)) {
            if((bufrxcom[7]=='&')&&(bufrxcom[8]=='J')&&(bufrxcom[9]=='O')&&(bufrxcom[10]=='N')) {
                memcpy(newid,&bufrxcom[11],8);
                sprintf(temp,"%02x%02x%02x%02x%02x%02x%02x%02x",newid[0],newid[1],newid[2],newid[3],
                        newid[4],newid[5],newid[6],newid[7]);
                printf("New entrants to the zigbee node ID:%s\n",temp);

                Address[0] = bufrxcom[19];
                Address[1] = bufrxcom[20];
                sprintf(temp,"%02x%02x",Address[0],Address[1]);
                printf("Network Address:%s\n",temp);		//若成功执行到这里表示你启动的zigbee节点成功加入试验箱的zigbee父节点（成功组网）

                /*建立数据库*/
                rc = sqlite3_open("test.db", &db);

                if (rc) {
                    fprintf(stderr, "Can't open database: %s\n", sqlite3_errmsg(db));
                    exit(0);
                } else {
                    fprintf(stderr, "Opened database successfully\n");
                }

                /*接下来会建立一张数据表*/
                sql = "DROP TABLE IF EXISTS Gas;"
                      "CREATE TABLE Gas(" \
                      "ID INTEGER PRIMARY KEY           ," \

                      "Gas       INTEGER      ," \

                      "CreatedTime TimeStamp NOT NULL DEFAULT (datetime('now','localtime')));";

                /* Execute SQL statement */
                rc = sqlite3_exec(db, sql, callback, 0, &zErrMsg);
                if (rc != SQLITE_OK) {
                    fprintf(stderr, "SQL error: %s\n", zErrMsg);
                    sqlite3_free(zErrMsg);
                } else {
                    fprintf(stdout, "Table created successfully\n");
                }

                sqlite3_close(db);

                while (1) {
                    rc = sqlite3_open("test.db", &db);
                    if (rc) {
                        continue;
                    } else {
                        sql = "INSERT INTO Gas (ID,Gas) VALUES (null,0); ";
                        rc = sqlite3_exec(db, sql, callback, 0, &zErrMsg);

                        int gas_value = read_and_wirte_temhum(CommFd);
                        snprintf(update, 1024, "UPDATE Gas set Gas= %d where ID=(SELECT max(ID) FROM Gas)", gas_value);
                        printf("%s\n", update);
                        rc = sqlite3_exec(db, update, callback, 0, &zErrMsg);
                        if (rc != SQLITE_OK) {
                            fprintf(stderr, "SQL error: %s\n", zErrMsg);
                            sqlite3_free(zErrMsg);
                        } else {
                            fprintf(stdout, "Table update successfully\n");
                            
                            // 连接PC并发送数据
                            int sockfd = -1;
                            for (int retry = 0; retry < 3; retry++) {
                                sockfd = connect_to_pc();
                                if (sockfd >= 0) break;
                                sleep(1);
                            }
                            
                            if (sockfd >= 0) {
                                send_data_to_pc(sockfd, db);
                                close(sockfd); // 发送完成后关闭连接
                            }
                        }

                        /*延迟2000ms*/
                        usleep(2000000);				
                    }
                                     
                    sqlite3_close(db);
                }
            }
        } else {
        }
    }
    return 0;
}

//sqlite3 test.db
//sqlite> .header on
//sqlite> .mode column
//sqlite> select * from Gas;
//ID          Gas  Humidity    CreatedTime
//----------  -----------  ----------  -------------------
//1           28.030001    53.00008    2021-10-25 06:05:04
//2           28.0         52.905098   2021-10-25 06:05:06
//3           27.969999    52.873428   2021-10-25 06:05:09

