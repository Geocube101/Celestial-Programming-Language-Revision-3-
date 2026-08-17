#pragma once

#include <algorithm>
#include <iterator>
#include <optional>
#include <vector>
#include <type_traits>

template <typename T, typename Elem = typename std::iterator_traits<decltype(std::begin(std::declval<T>()))>::value_type>
concept BackInsertable = requires(T collection, const Elem& element)
{
	{ std::back_inserter(collection) } -> std::convertible_to<std::back_insert_iterator<T>>;
	{ collection.push_back(element) };
};
template <typename T, typename Elem = typename std::iterator_traits<decltype(std::begin(std::declval<T>()))>::value_type>
concept Insertable = requires(T collection, const Elem& element)
{
	{ std::inserter(collection, collection.cbegin()) } -> std::convertible_to<std::insert_iterator<T>>;
	{ collection.insert(element) };
};

template <typename Container, typename Iter = decltype(std::begin(std::declval<const Container&>())), typename Elem = typename std::iterator_traits<Iter>::value_type>
class Stream
{
private:
	template <typename FunctionCallable, typename InputType, typename KeyType = std::invoke_result_t<FunctionCallable>>
		requires std::invocable<FunctionCallable, InputType>
	class SorterStreamIterator
	{
	private:
		bool Exhausted;
		bool Sorted;
		Iter Current;
		const Stream* Source;
		FunctionCallable KeyTransformer;
		std::vector<KeyType> SortedCollection;
		std::vector<KeyType>::const_iterator TrueIterator;

		void Sort()
		{

		}
	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = InputType;
		using difference_type = std::ptrdiff_t;
		using pointer = value_type*;
		using reference = value_type&;

		SorterStreamIterator(const Stream& source, Iter position, bool is_end, FunctionCallable key_transformer) : Exhausted(is_end), Current(position), Source(&source), KeyTransformer(key_transformer), Sorted(false) {}

		bool operator== (const SorterStreamIterator& other) const
		{
			return this->Source == other.Source && (this->Exhausted == other.Exhausted || this->Current == other.Current) && this->TrueIterator == other.TrueIterator;
		}

		SorterStreamIterator& operator++ ()
		{
			std::advance(this->TrueIterator, 1);
			return *this;
		}
		SorterStreamIterator operator++ (int)
		{
			FilterStreamIterator clone(*this);
			this->TrueIterator = std::next(this->TrueIterator);
			return clone;
		}
		SorterStreamIterator operator+ (difference_type offset)
		{
			return { *this->Source, std::next(this->TrueIterator, offset), this->Exhausted };
		}
		SorterStreamIterator& operator+= (difference_type offset)
		{
			std::advance(this->TrueIterator, offset);
			return *this;
		}

		SorterStreamIterator& operator-- ()
		{
			std::advance(this->TrueIterator, -1);
			return *this;
		}
		SorterStreamIterator operator-- (int)
		{
			TransformStreamIterator clone(*this);
			this->TrueIterator = std::prev(this->TrueIterator);
			return clone;
		}
		SorterStreamIterator operator- (difference_type offset)
		{
			return { *this->Source, std::prev(this->TrueIterator, offset), this->Exhausted };
		}
		SorterStreamIterator& operator-= (difference_type offset)
		{
			std::advance(this->TrueIterator, -offset);
			return *this;
		}

		value_type operator* () requires (sizeof(value_type) <= 8)
		{
			if (this->Sorted) return *this->TrueIterator;
			this->Sort();
			this->Sorted = true;
			this->SortedCollection = { this->Current, this->Source->end() };
			this->TrueIterator = this->SortedCollection.begin();
			return *this->TrueIterator;
		}
		const value_type& operator* () requires (sizeof(value_type) > 8)
		{
			if (this->Sorted) return *this->TrueIterator;
			this->Sort();
			this->Sorted = true;
			this->SortedCollection = { this->Current, this->Source->end() };
			this->TrueIterator = this->SortedCollection.begin();
			return *this->TrueIterator;
		}
	};

	template <typename FunctionCallable, typename InputType>
		requires std::invocable<FunctionCallable, InputType>&& std::is_convertible_v<std::invoke_result_t<FunctionCallable, InputType>, bool>
	class FilterStreamIterator
	{
	private:
		bool Exhausted;
		Iter Current;
		const Stream* Source;
		FunctionCallable Filter;
	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = InputType;
		using difference_type = std::ptrdiff_t;
		using pointer = value_type*;
		using reference = value_type&;

		FilterStreamIterator(const Stream& source, Iter position, bool is_end, FunctionCallable filter) : Exhausted(is_end), Current(position), Source(&source), Filter(filter) {}

		bool operator== (const FilterStreamIterator& other) const
		{
			if (other.Source == this->Source && other.Exhausted)
			{
				bool result;
				FilterStreamIterator* ptr = const_cast<FilterStreamIterator*>(this);
				while (!(ptr->Exhausted = this->Current == other.Current) && !(result = std::invoke(this->Filter, *this->Current))) std::advance(ptr->Current, 1);
				return this->Exhausted;
			}

			return this->Source == other.Source && (this->Exhausted == other.Exhausted || this->Current == other.Current);
		}

		FilterStreamIterator& operator++ ()
		{
			std::advance(this->Current, 1);
			return *this;
		}
		FilterStreamIterator operator++ (int)
		{
			FilterStreamIterator clone(*this);
			this->Current = std::next(this->Current);
			return clone;
		}
		FilterStreamIterator operator+ (difference_type offset)
		{
			return { *this->Source, std::next(this->Current, offset), this->Exhausted };
		}
		FilterStreamIterator& operator+= (difference_type offset)
		{
			std::advance(this->Current, offset);
			return *this;
		}

		FilterStreamIterator& operator-- ()
		{
			std::advance(this->Current, -1);
			return *this;
		}
		FilterStreamIterator operator-- (int)
		{
			TransformStreamIterator clone(*this);
			this->Current = std::prev(this->Current);
			return clone;
		}
		FilterStreamIterator operator- (difference_type offset)
		{
			return { *this->Source, std::prev(this->Current, offset), this->Exhausted };
		}
		FilterStreamIterator& operator-= (difference_type offset)
		{
			std::advance(this->Current, -offset);
			return *this;
		}

		value_type operator* () const requires (sizeof(value_type) <= 8)
		{
			return *this->Current;
		}
		const value_type& operator* () const requires (sizeof(value_type) > 8)
		{
			return *this->Current;
		}
	};

	template <typename FunctionCallable, typename InputType, typename OutputType>
		requires std::invocable<FunctionCallable, InputType> && std::is_convertible_v<std::invoke_result_t<FunctionCallable, InputType>, OutputType>
	class TransformStreamIterator
	{
	private:
		bool Exhausted;
		Iter Current;
		const Stream* Source;
		FunctionCallable Transformer;
	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = OutputType;
		using difference_type = std::ptrdiff_t;
		using pointer = value_type*;
		using reference = value_type&;

		TransformStreamIterator(const Stream& source, Iter position, bool is_end, FunctionCallable transformer) : Exhausted(is_end), Current(position), Source(&source), Transformer(transformer) {}

		bool operator== (const TransformStreamIterator& other) const
		{
			return this->Source == other.Source && (this->Exhausted == other.Exhausted || this->Current == other.Current);
		}

		TransformStreamIterator& operator++ ()
		{
			this->Current = std::next(this->Current);
			return *this;
		}
		TransformStreamIterator operator++ (int)
		{
			TransformStreamIterator clone(*this);
			this->Current = std::next(this->Current);
			return clone;
		}
		TransformStreamIterator operator+ (difference_type offset)
		{
			return { *this->Source, std::next(this->Current, offset), this->Exhausted };
		}

		TransformStreamIterator& operator-- ()
		{
			this->Current = std::prev(this->Current);
			return *this;
		}
		TransformStreamIterator operator-- (int)
		{
			TransformStreamIterator clone(*this);
			this->Current = std::prev(this->Current);
			return clone;
		}
		TransformStreamIterator operator- (difference_type offset)
		{
			return { *this->Source, std::prev(this->Current, offset), this->Exhausted };
		}

		value_type operator* () const
		{
			return std::invoke(this->Transformer, *this->Current);
		}
	};

	Iter Begin;
	Iter End;
public:
	Stream(const Container& container) : Begin(std::cbegin(container)), End(std::cend(container)) {}
	Stream(Iter begin, Iter end) : Begin(begin), End(end) {}

	template <typename Filter>
		requires std::invocable<Filter, Elem> && std::is_convertible_v<std::invoke_result_t<Filter, Elem>, bool>
	Stream<Container, FilterStreamIterator<Filter, Elem>, Elem> Filter(Filter filter) const
	{
		return { {*this, this->cbegin(), false, filter }, {*this, this->cend(), true, filter} };
	}

	template <typename Transformer, typename T = std::invoke_result_t<Transformer, Elem>>
		requires std::invocable<Transformer, Elem> && std::is_convertible_v<std::invoke_result_t<Transformer, Elem>, T>
	Stream<Container, TransformStreamIterator<Transformer, Elem, T>, T> Transform(Transformer transformer) const
	{
		return { {*this, this->cbegin(), false, transformer }, {*this, this->cend(), true, transformer} };
	}

	template <typename KeyTransformer, typename T = std::invoke_result_t<KeyTransformer, Elem>>
		requires std::invocable<KeyTransformer, Elem>
	Stream<Container, SorterStreamIterator<KeyTransformer, Elem>, Elem> Sort(KeyTransformer key_transformer = [](T elem) { return elem; })
	{
		return { {*this, this->cbegin(), false, key_transformer }, {*this, this->cend(), true, key_transformer} };
	}

	template <typename Callback>
		requires std::invocable<Callback, Elem>
	void ForEach(Callback callback)
	{
		for (const Elem& elem : *this) callback(elem);
	}

	bool Any() const
	{
		const Iter& begin = this->cbegin();
		const Iter& end = this->cend();
		return begin != end;
	}

	template <typename Predicate>
		requires std::invocable<Predicate, Elem> && std::is_convertible_v<std::invoke_result_t<Predicate, Elem>, bool>
	bool Any(Predicate predicate) const
	{
		Iter&& iter = this->cbegin();
		const Iter& end = this->cend();

		for (iter; iter != end; ++iter)
		{
			const Elem& elem = *iter;
			if (predicate(elem)) return true;
		}

		return false;
	}

	template <typename Predicate>
		requires std::invocable<Predicate, Elem>&& std::is_convertible_v<std::invoke_result_t<Predicate, Elem>, bool>
	bool All(Predicate predicate) const
	{
		Iter&& iter = this->cbegin();
		const Iter& end = this->cend();
		std::cout << "1\n";
		for (iter; iter != end; ++iter)
		{
			const Elem& elem = *iter;
			if (!predicate(elem)) return false;
		}

		return true;
	}

	size_t Count() const
	{
		size_t count = 0;
		Iter&& begin = this->cbegin();
		const Iter& end = this->cend();
		for (begin; begin != end; ++begin) ++count;
		return count;
	}

	Elem First() const requires (sizeof(Elem) <= 8)
	{
		return *this->cbegin();
	}
	const Elem& First() const requires (sizeof(Elem) > 8)
	{
		return *this->cbegin();
	}

	Elem FirstOrDefault(Elem default_) const requires (sizeof(Elem) <= 8)
	{
		const Iter& begin = this->cbegin();
		const Iter& end = this->cend();
		return (begin == end) ? default_ : *begin;
	}
	const Elem& FirstOrDefault(const Elem& default_) const requires (sizeof(Elem) > 8)
	{
		const Iter& begin = this->cbegin();
		const Iter& end = this->cend();
		return (begin == end) ? default_ : *begin;
	}

	template <typename Collector = Container>
		requires std::is_convertible_v<Elem, typename std::iterator_traits<decltype(std::cbegin(std::declval<Collector>()))>::value_type>
	void Populate(Collector& collection) const
	{
		collection.insert(collection.end(), this->cbegin(), this->cend());
	}

	template <typename Collector = Container>
		requires std::is_convertible_v<Elem, typename std::iterator_traits<decltype(std::cbegin(std::declval<Collector>()))>::value_type>
	Collector Collect() const
	{
		return { this->cbegin(), this->cend() };
	}

	Iter begin() const
	{
		return this->Begin;
	}
	Iter end() const
	{
		return this->End;
	}

	Iter cbegin() const
	{
		return this->Begin;
	}
	Iter cend() const
	{
		return this->End;
	}
};