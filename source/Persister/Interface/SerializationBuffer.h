#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>
#include <span>
#include <streambuf>

class SerializationBuffer : public std::streambuf
{
public:
    SerializationBuffer() { setp(_inlineBuffer.data(), _inlineBuffer.data() + _inlineBuffer.size()); }

    SerializationBuffer(SerializationBuffer const&) = delete;
    SerializationBuffer& operator=(SerializationBuffer const&) = delete;

    std::size_t getSize() const { return _completedSize + static_cast<std::size_t>(pptr() - pbase()); }

    template <typename Function>
    void forEachChunk(Function const& function)
    {
        if (_blocks.empty())
        {
            function(std::span<char>(_inlineBuffer.data(), getSize()));
            return;
        }
        function(std::span<char>(_inlineBuffer));
        for (std::size_t i = 0; i < _blocks.size(); ++i)
        {
            auto const& block = _blocks.at(i);
            auto size = i + 1 == _blocks.size() ? static_cast<std::size_t>(pptr() - pbase()) : block.size;
            function(std::span<char>(block.data.get(), size));
        }
    }

protected:
    int_type overflow(int_type value) override
    {
        if (traits_type::eq_int_type(value, traits_type::eof()))
        {
            return traits_type::not_eof(value);
        }
        if (pptr() == epptr())
        {
            grow();
        }
        *pptr() = traits_type::to_char_type(value);
        pbump(1);
        return value;
    }

    std::streamsize xsputn(char const* data, std::streamsize count) override
    {
        if (count <= 0)
        {
            return 0;
        }
        auto remaining = count;
        while (remaining > 0)
        {
            if (pptr() == epptr())
            {
                grow();
            }
            auto size = std::min(remaining, static_cast<std::streamsize>(epptr() - pptr()));
            std::memcpy(pptr(), data, static_cast<std::size_t>(size));
            pbump(static_cast<int>(size));
            data += size;
            remaining -= size;
        }
        return count;
    }

private:
    void grow()
    {
        auto data = std::make_unique_for_overwrite<char[]>(_nextBlockSize);
        _blocks.push_back({std::move(data), _nextBlockSize});
        _completedSize += static_cast<std::size_t>(pptr() - pbase());
        auto const& block = _blocks.back();
        setp(block.data.get(), block.data.get() + block.size);
        _nextBlockSize = std::min(_nextBlockSize * 2, MAX_BLOCK_SIZE);
    }

    struct Block
    {
        std::unique_ptr<char[]> data;
        std::size_t size;
    };

    static constexpr std::size_t INLINE_BUFFER_SIZE = 512;
    static constexpr std::size_t MAX_BLOCK_SIZE = 64 * 1024;
    std::array<char, INLINE_BUFFER_SIZE> _inlineBuffer;
    std::vector<Block> _blocks;
    std::size_t _completedSize = 0;
    std::size_t _nextBlockSize = INLINE_BUFFER_SIZE * 2;
};
