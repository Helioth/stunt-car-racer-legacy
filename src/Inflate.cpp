/**************************************************************************

    Inflate.cpp - Unpacks what is inside the PNG pictures (RFC 1950 and 1951)

 **************************************************************************/

#include <algorithm>
#include "Inflate.h"

#define LONGEST_CODE	(15)
#define LARGEST_FILE	(16 << 20)

namespace
{

// Letters sorted by the length of their code: the codes of each length follow one another
struct Codes
{
	int count[LONGEST_CODE + 1];
	std::vector<int> letters;

	Codes( const uint8_t *lengths, int number );
};

Codes::Codes( const uint8_t *lengths, int number ) : letters(number)
{
	int first[LONGEST_CODE + 2] = { 0 };

	std::fill(count, count + LONGEST_CODE + 1, 0);
	for (int i = 0; i < number; i++)
		count[lengths[i]]++;
	count[0] = 0;
	for (int i = 0; i <= LONGEST_CODE; i++)
		first[i + 1] = first[i] + count[i];
	for (int i = 0; i < number; i++)
		if (lengths[i])
			letters[first[lengths[i]]++] = i;
}

struct Damaged {};

class Unpacker
{
public:
	Unpacker( const std::vector<uint8_t> &source, std::vector<uint8_t> &target ) : in(source), out(target), at(2), bits(0), held(0) {}
	void Run( void );

private:
	int Bits( int number );
	int Letter( const Codes &codes );
	void Stored( void );
	void ReadCodes( void );
	void Block( const Codes &letters, const Codes &distances );

	const std::vector<uint8_t> &in;
	std::vector<uint8_t> &out;
	size_t at;
	uint32_t bits;
	int held;
};

int Unpacker::Bits( int number )
{
	while (held < number)
	{
		if (at >= in.size())
			throw Damaged();
		bits |= static_cast<uint32_t>(in[at++]) << held;
		held += 8;
	}
	const int value = bits & ((1u << number) - 1);
	bits >>= number;
	held -= number;
	return value;
}

int Unpacker::Letter( const Codes &codes )
{
	int code = 0, first = 0, index = 0;

	for (int length = 1; length <= LONGEST_CODE; length++)
	{
		code |= Bits(1);
		if (code - first < codes.count[length])
			return codes.letters[index + code - first];
		index += codes.count[length];
		first = (first + codes.count[length]) << 1;
		code <<= 1;
	}
	throw Damaged();
}

void Unpacker::Stored( void )
{
	bits = held = 0;
	const int length = Bits(16);
	Bits(16);
	if (in.size() - at < static_cast<size_t>(length))
		throw Damaged();
	out.insert(out.end(), in.begin() + at, in.begin() + at + length);
	at += length;
}

void Unpacker::Block( const Codes &letters, const Codes &distances )
{
	static const int length_start[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
	static const int length_bits[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };

	for (;;)
	{
		const int letter = Letter(letters);
		if (letter < 256)
		{
			out.push_back(static_cast<uint8_t>(letter));
			continue;
		}
		if (letter == 256)
			return;
		if (letter > 285)
			throw Damaged();
		int length = length_start[letter - 257] + Bits(length_bits[letter - 257]);
		const int code = Letter(distances);
		if (code > 29)
			throw Damaged();
		const int extra = (code < 4) ? 0 : code / 2 - 1;
		const size_t distance = ((code < 4) ? code : (2 + (code & 1)) << extra) + 1 + Bits(extra);
		if ((distance > out.size()) || (out.size() > LARGEST_FILE))
			throw Damaged();
		while (length--)
			out.push_back(out[out.size() - distance]);
	}
}

void Unpacker::ReadCodes( void )
{
	static const uint8_t order[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
	const int letters = Bits(5) + 257, distances = Bits(5) + 1, given = Bits(4) + 4;
	uint8_t lengths[288 + 32 + 138] = { 0 }, first[19] = { 0 };

	for (int i = 0; i < given; i++)
		first[order[i]] = static_cast<uint8_t>(Bits(3));
	const Codes codes(first, 19);
	for (int i = 0; i < letters + distances; )
	{
		const int letter = Letter(codes);
		if (letter < 16)
			lengths[i++] = static_cast<uint8_t>(letter);
		else
		{
			if ((letter == 16) && (i == 0))
				throw Damaged();
			const uint8_t same = (letter == 16) ? lengths[i - 1] : 0;
			for (int n = (letter == 16) ? 3 + Bits(2) : (letter == 17) ? 3 + Bits(3) : 11 + Bits(7); n; n--)
				lengths[i++] = same;
		}
	}
	Block(Codes(lengths, letters), Codes(lengths + letters, distances));
}

void Unpacker::Run( void )
{
	uint8_t usual[288 + 30];
	for (int i = 0; i < 288 + 30; i++)
		usual[i] = (i < 144) ? 8 : (i < 256) ? 9 : (i < 280) ? 7 : (i < 288) ? 8 : 5;

	for (bool last = false; !last; )
	{
		last = (Bits(1) != 0);
		switch (Bits(2))
		{
		case 0:		Stored();												break;
		case 1:		Block(Codes(usual, 288), Codes(usual + 288, 30));		break;
		case 2:		ReadCodes();											break;
		default:	throw Damaged();
		}
	}
}

}

bool Inflate( const std::vector<uint8_t> &packed, std::vector<uint8_t> *unpacked )
{
	unpacked->clear();
	try
	{
		Unpacker(packed, *unpacked).Run();
	}
	catch (const Damaged &)
	{
		return false;
	}
	return true;
}
