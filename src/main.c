#include <stdio.h>
#include <stdint.h>
#include <stdlib.h> //atoi
#include <unistd.h>
#include <time.h>
#include <pigpio.h>

// gcc -Wall -o multiboot main.c -lpigpio

int spi;
int spiSpeed;
struct timespec ts = {0, 10 * 1000000};		// wait 10ms

uint32_t WriteSPI32NoDebug(uint32_t w){
	char send[4];
	char recv[4];

	send[3] = (w & 0x000000ff);
	send[2] = (w & 0x0000ff00) >>  8;
	send[1] = (w & 0x00ff0000) >> 16;
	send[0] = (w & 0xff000000) >> 24;

	spiXfer(spi, send, recv, 4);

	uint32_t ret = 0;

	ret += ((unsigned char)recv[0]) << 24;
	ret += ((unsigned char)recv[1]) << 16;
	ret += ((unsigned char)recv[2]) <<  8;
	ret += ((unsigned char)recv[3]);

	return ret;
}

uint32_t WriteSPI32(uint32_t w, char* msg)
{
	uint32_t r = WriteSPI32NoDebug(w);

	printf("| 0x%08x-0x%08x | %s\n", r, w, msg);
	return r;
}

void WaitSPI32(uint32_t w, uint32_t comp, char* msg)
{
	printf("%s\n", msg);
	uint32_t r;

	do{
		r = WriteSPI32NoDebug(w);
		nanosleep(&ts, NULL);

	} while(r != comp);
}

int main(int argc, char *argv[]){

	//check file arguments because yeah (that wasn't even a thing before :sob:)
	if(argc==1){ //if the program is launched alone without args
		printf("Seems you ran the program without any arguments.\n");
		//             0  1          2
		printf("Usage: %s <ROM FILE> [SPI SPEED]\n", argv[0]);
		printf("Run `%s h` for more helping details\n", argv[0]);
		return 1;
	}

	if(argc>=3){
		spiSpeed = atoi(argv[2]);
		printf("SPI transfer speed set to %dKbits/s (%dKB/s)\n", spiSpeed/1000, spiSpeed/8192);
	} else {
		spiSpeed = 50000; //default value of 50kib/s
	}

	FILE *fp = fopen(argv[1], "rb");
	if(fp == NULL){
		printf("Error: Can't open file %s\n", argv[1]);
		return 1;
	}

	fseek(fp, 0L, SEEK_END);
	long fsize = (ftell(fp) + 0x0f) & 0xfffffff0;

	if(fsize > 0x40000){
		printf("Error: ROM file can't be more than 256KB in size'\n");
		return 2;
	}

	fseek(fp, 0L, SEEK_SET);
	long fcnt = 0;

	uint32_t r, w, w2;
	uint32_t i, bit;

	if(gpioInitialise() < 0){
		return 3;
	}

	spi = spiOpen(0, spiSpeed, 3);

	if(spi < 0){
		return 4;
	}

	WaitSPI32(0x00006202, 0x72026202, "Looking for GBA"); //damn, here starts the weird hardcoded magic numbers lol

	r = WriteSPI32(0x00006202, "-- Found GBA! --");
	r = WriteSPI32(0x00006102, "Recognition OK");

	for(i=0; i<=0x5f; i++){
		w = getc(fp);
		w = getc(fp) << 8 | w;
		fcnt += 2;

		r = WriteSPI32NoDebug(w);
	}

	//me when i first read that code: "tf is this shi"
	r = WriteSPI32(0x00006200, "Transfer of header data complete");
	r = WriteSPI32(0x00006202, "Exchange master/slave info again");
	r = WriteSPI32(0x000063d1, "Send palette data");
	r = WriteSPI32(0x000063d1, "Send palette data, receive 0x73hh****");  

	uint32_t m = ((r & 0x00ff0000) >>  8) + 0xffff00d1;
	uint32_t h = ((r & 0x00ff0000) >> 16) + 0xf;

	r = WriteSPI32((((r >> 16) + 0xf) & 0xff) | 0x00006400, "Send handshake data");
	r = WriteSPI32((fsize - 0x190) / 4, "Send length info, receive seed 0x**cc****");

	uint32_t f = (((r & 0x00ff0000) >> 8) + h) | 0xffff0000;
	uint32_t c = 0x0000c387;


	printf("Send encrypted data(NoDebug)\n");

	//from what i can understand, this packs bits by 32 and send then to the console via SPI
	while(fcnt < fsize){
		w = getc(fp);
		w = getc(fp) <<  8 | w;
		w = getc(fp) << 16 | w;
		w = getc(fp) << 24 | w;

		w2 = w;

		for(bit=0; bit<32; bit++){
			if((c ^ w) & 0x01){
				c = (c >> 1) ^ 0x0000c37b;
			} else {
				c = c >> 1;
			}
			w = w >> 1;
		}

		m = (0x6f646573 * m) + 1;
		//when this was originally written, only god and the developper understood it
		//now, only god does, and he is struggling
		WriteSPI32NoDebug(w2 ^ ((~(0x02000000 + fcnt)) + 1) ^m ^0x43202f2f);
		fcnt = fcnt + 4;
	}

	fclose(fp);

	for(bit=0; bit<32; bit++){
		if((c ^ f) & 0x01){
			c =( c >> 1) ^ 0x0000c37b;
		} else {
			c = c >> 1;
		}

		f = f >> 1;
	}

	WaitSPI32(0x00000065, 0x00750065, "Waiting for GBA to respond with CRC...");

	r = WriteSPI32(0x00000066, "GBA ready with CRC");
	r = WriteSPI32(c,          "Exchaning checksum");

	printf("[ MULTIBOOT DONE ]\n");

	spiClose(spi);

	return 0;
}
