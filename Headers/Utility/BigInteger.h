#pragma once

#include <string>

#include "StandardUtil.h"

class Integral {};

template <byte Size, bool Signed>
class BigInt : public Integral
{
private:
	byte IntParts[Size];

	template <byte, bool>
	friend class BigInt;
public:
	BigInt() {}
	BigInt(bool x)
	{
		for (byte i = 1; i < Size; ++i) this->IntParts[i] = 0;
		this->IntParts[0] = static_cast<byte>(x);
	}
	BigInt(char x)
	{
		for (byte i = 1; i < Size; ++i) this->IntParts[i] = 0;
		this->IntParts[0] = static_cast<byte>(x);
	}
	BigInt(short x)
	{
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(int x)
	{
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(long x)
	{
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(long long x)
	{
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(unsigned short x)
	{
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = 0;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(unsigned int x)
	{
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = 0;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(unsigned long x)
	{
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = 0;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(unsigned long long x)
	{
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = 0;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(float y)
	{
		int64_t x = static_cast<int64_t>(y);
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(double y)
	{
		int64_t x = static_cast<int64_t>(y);
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}
	BigInt(long double y)
	{
		int64_t x = static_cast<int64_t>(y);
		byte fill = (x < 0) ? 0xFF : 0;
		for (byte i = sizeof(x); i < Size; ++i) this->IntParts[i] = fill;
		for (byte i = 0; i < sizeof(x); ++i) this->IntParts[i] = static_cast<byte>((x >> (i << 3)) & 0xFF);
	}

	/* operator== */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	bool operator== (T other) const
	{
		return *this == BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	bool operator== (T other) const
	{
		return *this == BigInt<Size, false>(other);
	}

	bool operator== (const BigInt<Size, Signed>& other) const
	{
		for (byte i = 0; i < Size; ++i) if (this->IntParts[i] != other.IntParts[i]) return false;
		return true;
	}
	bool operator== (const BigInt<Size, !Signed>& other) const
	{
		for (byte i = 0; i < Size; ++i) if (this->IntParts[i] != other.IntParts[i]) return false;
		return true;
	}

	/* operator< */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	bool operator< (T other) const
	{
		return *this < BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	bool operator< (T other) const
	{
		return *this < BigInt<Size, false>(other);
	}

	bool operator< (const BigInt<Size, Signed>& other) const
	{
		BigInt result = *this - other;
		return result.IntParts[Size - 1] & 0b10000000;
	}
	bool operator< (const BigInt<Size, !Signed>& other) const
	{
		BigInt result = *this - other;
		return result.IntParts[Size - 1] & 0b10000000;
	}

	/* operator> */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	bool operator> (T other) const
	{
		return *this > BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	bool operator> (T other) const
	{
		return *this > BigInt<Size, false>(other);
	}

	bool operator> (const BigInt<Size, Signed>& other) const
	{
		BigInt result = other - *this;
		return result.IntParts[Size - 1] & 0b10000000;
	}
	bool operator> (const BigInt<Size, !Signed>& other) const
	{
		BigInt result = other - *this;
		return result.IntParts[Size - 1] & 0b10000000;
	}

	/* operator<= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	bool operator<= (T other) const
	{
		return *this <= BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	bool operator<= (T other) const
	{
		return *this <= BigInt<Size, false>(other);
	}

	bool operator<= (const BigInt<Size, Signed>& other) const
	{
		return *this == other || *this < other;
	}
	bool operator<= (const BigInt<Size, !Signed>& other) const
	{
		return *this == other || *this < other;
	}

	/* operator>= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	bool operator>= (T other) const
	{
		return *this >= BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	bool operator>= (T other) const
	{
		return *this >= BigInt<Size, false>(other);
	}

	bool operator>= (const BigInt<Size, Signed>& other) const
	{
		return *this == other || *this > other;
	}
	bool operator>= (const BigInt<Size, !Signed>& other) const
	{
		return *this == other || *this > other;
	}

	/* operator+- */
	BigInt operator+ ()
	{
		return *this;
	}

	BigInt operator- ()
	{
		return ~(*this) + 1;
	}

	/* operator+ */
	template <typename T>
		requires std::is_integral_v<T> && std::is_signed_v<T>
	BigInt operator+ (T other) const
	{
		return *this + BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T> && std::is_unsigned_v<T>
	BigInt operator+ (T other) const
	{
		return *this + BigInt<Size, false>(other);
	}

	BigInt operator+ (const BigInt<Size, Signed>& other) const
	{
		uint16_t carry = 0;
		BigInt<Size, Signed> output;

		for (byte i = 0; i < Size; ++i)
		{
			uint16_t result = this->IntParts[i] + other.IntParts[i] + carry;

			if (result > 0xFF)
			{
				carry = result - 0xFF;
				result = 0xFF;
			}
			else carry = 0;
			
			output.IntParts[i] = result;
		}

		return output;
	}
	BigInt operator+ (const BigInt<Size, !Signed>& other) const
	{
		uint16_t carry = 0;
		BigInt<Size, Signed> output;

		for (byte i = 0; i < Size; ++i)
		{
			uint16_t result = this->IntParts[i] + other.IntParts[i] + carry;

			if (result > 0xFF)
			{
				carry = result - 0xFF;
				result = 0xFF;
			}
			else carry = 0;

			output.IntParts[i] = result;
		}

		return output;
	}

	/* operator+= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt& operator+= (T other)
	{
		return *this += BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt& operator+= (T other)
	{
		return *this += BigInt<Size, false>(other);
	}

	BigInt& operator+= (const BigInt<Size, Signed>& other)
	{
		uint16_t carry = 0;

		for (byte i = 0; i < Size; ++i)
		{
			uint16_t result = this->IntParts[i] + other.IntParts[i] + carry;

			if (result > 0xFF)
			{
				carry = result - 0xFF;
				result = 0xFF;
			}
			else carry = 0;

			this->IntParts[i] = result;
		}

		return *this;
	}
	BigInt& operator+= (const BigInt<Size, !Signed>& other)
	{
		uint16_t carry = 0;

		for (byte i = 0; i < Size; ++i)
		{
			uint16_t result = this->IntParts[i] + other.IntParts[i] + carry;

			if (result > 0xFF)
			{
				carry = result - 0xFF;
				result = 0xFF;
			}
			else carry = 0;

			this->IntParts[i] = result;
		}

		return *this;
	}

	/* operator- */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt operator- (T other) const
	{
		return *this - BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt operator- (T other) const
	{
		return *this - BigInt<Size, false>(other);
	}

	BigInt operator- (const BigInt<Size, Signed>& other) const
	{
		bool carry = false;
		BigInt<Size, Signed> output;

		for (byte i = 0; i < Size; ++i)
		{
			int16_t result = this->IntParts[i] - other.IntParts[i] - carry;

			if (result < 0)
			{
				carry = true;
				result += 256;
			}
			else carry = false;

			output.IntParts[i] = result;
		}

		return output;
	}
	BigInt operator- (const BigInt<Size, !Signed>& other) const
	{
		bool carry = false;
		BigInt<Size, Signed> output;

		for (byte i = 0; i < Size; ++i)
		{
			int16_t result = this->IntParts[i] - other.IntParts[i] - carry;

			if (result < 0)
			{
				carry = true;
				result += 256;
			}
			else carry = false;

			output.IntParts[i] = result;
		}

		return output;
	}

	/* operator-= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt& operator-= (T other)
	{
		return *this -= BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt& operator-= (T other)
	{
		return *this -= BigInt<Size, false>(other);
	}

	BigInt& operator-= (const BigInt<Size, Signed>& other)
	{
		bool carry = false;

		for (byte i = 0; i < Size; ++i)
		{
			int16_t result = this->IntParts[i] - other.IntParts[i] - carry;

			if (result < 0)
			{
				carry = true;
				result += 256;
			}
			else carry = false;

			this->IntParts[i] = result;
		}

		return *this;
	}
	BigInt& operator-= (const BigInt<Size, !Signed>& other)
	{
		bool carry = false;

		for (byte i = 0; i < Size; ++i)
		{
			int16_t result = this->IntParts[i] - other.IntParts[i] - carry;

			if (result < 0)
			{
				carry = true;
				result += 256;
			}
			else carry = false;

			this->IntParts[i] = result;
		}

		return *this;
	}

	/* operator* */

	/* operator/ */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt operator/ (T other) const
	{
		return *this / BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt operator/ (T other) const
	{
		return *this / BigInt<Size, false>(other);
	}

	BigInt operator/ (BigInt<Size, Signed> b) const
	{
		if (b == 0) throw std::runtime_error("divide by 0");
		else if (*this == b) return 1;

		size_t alignment = 0;
		BigInt q = 0;
		BigInt a(*this);

		while (b < *this)
		{
			alignment++;
			b <<= 1;
		}
		
		if (alignment)
		{
			--alignment;
			b >>= 1;
		}
		
		for (byte i = 0; i < Size; ++i)
		{
			BigInt t = a - b;

			if (t >= 0)
			{
				q |= 1;
				a = t;
			}

			q <<= 1;
			a <<= 1;
		}
		
		return q >> alignment;
	}
	BigInt operator/ (BigInt<Size, !Signed> other) const
	{
		
	}

	/* operator& */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt operator& (T other) const
	{
		return *this & BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt operator& (T other) const
	{
		return *this & BigInt<Size, false>(other);
	}

	BigInt operator& (const BigInt<Size, Signed>& other) const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = this->IntParts[i] & other.IntParts[i];
		return copy;
	}
	BigInt operator& (const BigInt<Size, !Signed>& other) const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = this->IntParts[i] & other.IntParts[i];
		return copy;
	}

	/* operator&= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt& operator&= (T other)
	{
		return *this &= BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt& operator&= (T other)
	{
		return *this &= BigInt<Size, false>(other);
	}

	BigInt& operator&= (const BigInt<Size, Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] &= other.IntParts[i];
		return *this;
	}
	BigInt& operator&= (const BigInt<Size, !Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] &= other.IntParts[i];
		return *this;
	}

	/* operator| */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt operator| (T other) const
	{
		return *this | BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt operator| (T other) const
	{
		return *this | BigInt<Size, false>(other);
	}

	BigInt operator| (const BigInt<Size, Signed>& other) const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = this->IntParts[i] | other.IntParts[i];
		return copy;
	}
	BigInt operator| (const BigInt<Size, !Signed>& other) const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = this->IntParts[i] | other.IntParts[i];
		return copy;
	}

	/* operator&= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt& operator|= (T other)
	{
		return *this |= BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt& operator|= (T other)
	{
		return *this |= BigInt<Size, false>(other);
	}

	BigInt& operator|= (const BigInt<Size, Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] |= other.IntParts[i];
		return *this;
	}
	BigInt& operator|= (const BigInt<Size, !Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] |= other.IntParts[i];
		return *this;
	}

	/* operator^ */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt operator^ (T other) const
	{
		return *this ^ BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt operator^ (T other) const
	{
		return *this ^ BigInt<Size, false>(other);
	}

	BigInt operator^ (const BigInt<Size, Signed>& other) const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = this->IntParts[i] ^ other.IntParts[i];
		return copy;
	}
	BigInt operator^ (const BigInt<Size, !Signed>& other) const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = this->IntParts[i] ^ other.IntParts[i];
		return copy;
	}

	/* operator&= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt& operator^= (T other)
	{
		return *this ^= BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt& operator^= (T other)
	{
		return *this ^= BigInt<Size, false>(other);
	}

	BigInt& operator^= (const BigInt<Size, Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] ^= other.IntParts[i];
		return *this;
	}
	BigInt& operator^= (const BigInt<Size, !Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] ^= other.IntParts[i];
		return *this;
	}

	/* operator<< */
	BigInt operator<< (const unsigned long long other) const
	{
		BigInt copy(0);
		const unsigned long long byte_places = other >> 3;
		const byte bit_places = static_cast<byte>(other - (byte_places << 3));
		const byte mask = 0xFF << bit_places;
		byte carry = 0;
		
		for (byte i = 0; i < Size; ++i)
		{
			const unsigned long long byte_index = i + byte_places;
			if (byte_index >= Size) continue;
			byte value = this->IntParts[i];
			copy.IntParts[byte_index] = ((value << bit_places) &mask) | carry;
			carry = value & ~mask;
		}

		return copy;
	}
	BigInt& operator<<= (const unsigned long long other)
	{
		BigInt copy(*this);
		const unsigned long long byte_places = other >> 3;
		const byte bit_places = static_cast<byte>(other - (byte_places << 3));
		const byte mask = 0xFF << bit_places;
		byte carry = 0;

		for (byte i = 0; i < Size; ++i)
		{
			const unsigned long long byte_index = i + byte_places;
			if (byte_index >= Size) continue;
			byte value = this->IntParts[i];
			copy.IntParts[byte_index] = ((value << bit_places) & mask) | carry;
			carry = value & ~mask;
		}

		return *this = copy;
	}

	/* operator>> */
	BigInt operator>> (const unsigned long long other) const
	{
		BigInt copy(0);
		const unsigned long long byte_places = other >> 3;
		const byte bit_places = static_cast<byte>(other - (byte_places << 3));
		const byte mask = 0xFF >> bit_places;
		byte carry = 0;

		for (byte i = Size; i > 0; --i)
		{
			const unsigned long long byte_index = i - 1 + byte_places;
			if (byte_index >= Size) continue;
			byte value = this->IntParts[byte_index];
			copy.IntParts[i - 1] = ((value >> bit_places) & mask) | carry;
			carry = value & ~mask;
		}

		return copy;
	}
	BigInt& operator>>= (const unsigned long long other)
	{
		BigInt copy(*this);
		const unsigned long long byte_places = other >> 3;
		const byte bit_places = static_cast<byte>(other - (byte_places << 3));
		const byte mask = 0xFF >> bit_places;
		byte carry = 0;

		for (byte i = Size; i > 0; --i)
		{
			const unsigned long long byte_index = i - 1 + byte_places;
			if (byte_index >= Size) continue;
			byte value = this->IntParts[byte_index];
			copy.IntParts[i - 1] = ((value >> bit_places) & mask) | carry;
			carry = value & ~mask;
		}

		return *this = copy;
	}

	/* operator~ */
	BigInt operator~ () const
	{
		BigInt copy;
		for (byte i = 0; i < Size; ++i) copy.IntParts[i] = ~this->IntParts[i];
		return copy;
	}

	/* operator= */
	template <typename T>
		requires std::is_integral_v<T>&& std::is_signed_v<T>
	BigInt& operator= (T other)
	{
		return *this = BigInt<Size, true>(other);
	}
	template <typename T>
		requires std::is_integral_v<T>&& std::is_unsigned_v<T>
	BigInt& operator= (T other)
	{
		return *this = BigInt<Size, false>(other);
	}

	BigInt& operator= (const BigInt<Size, Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] = other.IntParts[i];
		return *this;
	}
	BigInt& operator= (const BigInt<Size, !Signed>& other)
	{
		for (byte i = 0; i < Size; ++i) this->IntParts[i] = other.IntParts[i];
		return *this;
	}

	/* Castors */
	explicit operator bool() const
	{
		return this->IntParts[0];
	}
	explicit operator char() const
	{
		return this->IntParts[0];
	}
	explicit operator short() const
	{
		return *pointer_cast<const short>(this);
	}
	explicit operator int() const
	{
		return *pointer_cast<const int>(this);
	}
	explicit operator long() const
	{
		return *pointer_cast<const long>(this);
	}
	explicit operator long long() const
	{
		return *pointer_cast<const long long>(this);
	}
	explicit operator unsigned short() const
	{
		return *pointer_cast<const unsigned short>(this);
	}
	explicit operator unsigned int() const
	{
		return *pointer_cast<const unsigned int>(this);
	}
	explicit operator unsigned long() const
	{
		return *pointer_cast<const unsigned long>(this);
	}
	explicit operator unsigned long long() const
	{
		return *pointer_cast<const unsigned long long>(this);
	}
	explicit operator float() const
	{
		if constexpr (Signed)
		{
			bool neg = this->IntParts[Size - 1] & 0b10000000;

			if (neg)
			{
				const BigInt& twos = ~(*this) + 1;
				float x = 0;
				for (byte i = Size - 1; i > 0; --i) x = x * 256 + twos.IntParts[i - 1];
				return -x;
			}
			else
			{
				float x = 0;
				for (byte i = Size - 1; i > 0; --i) x = x * 256 + this->IntParts[i - 1];
				return x;
			}
		}
		else
		{
			float x = 0;
			for (byte i = Size; i > 0; --i) x = x * 256 + this->IntParts[i - 1];
			return x;
		}
	}
	explicit operator double() const
	{
		if constexpr (Signed)
		{
			bool neg = this->IntParts[Size - 1] & 0b10000000;

			if (neg)
			{
				const BigInt& twos = ~(*this) + 1;
				double x = 0;
				for (byte i = Size - 1; i > 0; --i) x = x * 256 + twos.IntParts[i - 1];
				return -x;
			}
			else
			{
				double x = 0;
				for (byte i = Size - 1; i > 0; --i) x = x * 256 + this->IntParts[i - 1];
				return x;
			}
		}
		else
		{
			double x = 0;
			for (byte i = Size; i > 0; --i) x = x * 256 + this->IntParts[i - 1];
			return x;
		}
	}

	friend std::ostream& operator<< (std::ostream& os, const BigInt& bigint)
	{
		os << std::hex;
		for (byte i = Size; i > 0; --i) os << std::format("{:02X}", bigint.IntParts[i - 1]);
		os << std::dec;
		return os;
	}
};

typedef BigInt<3, true> int24_t;
typedef BigInt<3, false> uint24_t;
typedef BigInt<16, true> int128_t;
typedef BigInt<16, false> uint128_t;