/*
Byte based adaptive run length encoding

Copyright 2025 Ahmet Inan <xdsopl@gmail.com>
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define OBUFFER 65536
static size_t obytes;
static unsigned char obuffer[OBUFFER];

int putbyte(int byte) {
	if (obytes >= OBUFFER) {
		if (obytes != fwrite(obuffer, 1, OBUFFER, stdout))
			return 1;
		obytes = 0;
	}
	obuffer[obytes++] = byte;
	return 0;
}

int flush_obuffer() {
	return (obytes > 0 && obytes != fwrite(obuffer, 1, obytes, stdout)) || fflush(stdout);
}

#define IBUFFER 65536
static size_t ibytes, ileft;
static unsigned char ibuffer[IBUFFER];

int fill_ibuffer() {
	return !(ileft = fread(ibuffer, 1, IBUFFER, stdin));
}

int getbyte() {
	if (ibytes >= ileft) {
		if (ileft < IBUFFER)
			return EOF;
		ileft = fread(ibuffer, 1, IBUFFER, stdin);
		if (ileft == 0)
			return EOF;
		ibytes = 0;
	}
	return ibuffer[ibytes++];
}

int put_leb128(int value)
{
	while (value >= 128) {
		if (putbyte((value & 127) | 128))
			return 1;
		value >>= 7;
	}
	return putbyte(value);
}

int get_leb128()
{
	int byte, shift = 0, value = 0;
	while ((byte = getbyte()) >= 128) {
		if (shift >= 21)
			return EOF;
		value |= (byte & 127) << shift;
		shift += 7;
	}
	if (byte < 0)
		return byte;
	return value | (byte << shift);
}

#define MAX_RUN 268435455
#define MAX_SCORE 16
#define MAX_RESUME 4
static int8_t score[256], resume[256];

int clamp(int value, int max) {
	return value > max ? max : value < -max ? -max : value;
}

int minimum(int byte) {
	if (score[byte] > MAX_SCORE / 2)
		return 1;
	if (score[byte] > -MAX_SCORE / 2)
		return 2;
	return 3;
}

void update_score(int byte, int run) {
	score[byte] = clamp(score[byte] + (run < 3 ? -1 : 3), MAX_SCORE);
}

void update_resume(int byte, int resumed) {
	resume[byte] = clamp(resume[byte] + (resumed ? 1 : -1), MAX_RESUME);
}

static int last = EOF, single;

void update(int byte, int run, int counted) {
	update_score(byte, run);
	if (single)
		update_resume(last, byte == last);
	single = !counted && !single && run == 1 && last != EOF;
	if (counted)
		last = byte;
	else if (!single)
		last = EOF;
}

int resuming() {
	return last != EOF && !single && resume[last] > 0;
}

void resumed(int run) {
	update_resume(last, run > 0);
	if (run > 0)
		update_score(last, run);
	else
		last = EOF;
}

int put_run(int byte, int run) {
	while (run--)
		if (putbyte(byte))
			return 1;
	return 0;
}

int encode() {
	if (fill_ibuffer())
		return ferror(stdin) != 0;
	int next, byte = getbyte();
	while (byte != EOF) {
		int run = 1, min = minimum(byte);
		while ((next = getbyte()) == byte && run < MAX_RUN)
			++run;
		int counted = run >= min;
		if (put_run(byte, counted ? min : run))
			return 1;
		if (counted && put_leb128(run - min))
			return 1;
		update(byte, run, counted);
		while (next != EOF && resuming()) {
			if (putbyte(next))
				return 1;
			run = 0;
			while ((next = getbyte()) == last && run < MAX_RUN)
				++run;
			if (put_leb128(run))
				return 1;
			resumed(run);
		}
		byte = next;
	}
	if (flush_obuffer())
		return 1;
	return ferror(stdin) != 0;
}

int decode() {
	if (fill_ibuffer())
		return ferror(stdin) != 0;
	int next = EOF, byte = getbyte();
	while (byte != EOF) {
		int run = 1, min = minimum(byte);
		while (run < min && (next = getbyte()) == byte)
			++run;
		int counted = run == min;
		if (counted) {
			int count = get_leb128();
			if (count == EOF)
				return 1;
			run += count;
			next = getbyte();
		}
		if (put_run(byte, run))
			return 1;
		update(byte, run, counted);
		while (next != EOF && resuming()) {
			run = get_leb128();
			if (run == EOF || putbyte(next) || put_run(last, run))
				return 1;
			resumed(run);
			next = getbyte();
		}
		byte = next;
	}
	if (flush_obuffer())
		return 1;
	return ferror(stdin) != 0;
}

int main(int argc, char **argv) {
	if (argc == 2 && *argv[1] == 'e')
		return encode();
	if (argc == 2 && *argv[1] == 'd')
		return decode();
	fprintf(stderr, "usage: %s e|d < input > output\n", argc > 0 ? argv[0] : "orleis");
	return 1;
}
