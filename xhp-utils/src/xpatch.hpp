#pragma once
#include <cstdint>
#include <concepts>

namespace xpatch 
{
	
	union uniptr_t
	{
		void* ptr;
		std::intptr_t   intptr;
		std::uintptr_t uintptr;

		inline ~uniptr_t() noexcept 
		{
			this->ptr = nullptr;			
		}

		inline uniptr_t() noexcept : ptr{ nullptr } 
		{
		}

		inline uniptr_t(void* _ptr) noexcept : ptr{ _ptr }
		{
		}

		template<class T>
		requires (std::is_member_function_pointer_v<std::remove_reference_t<T>> || 
				  std::is_function_v<std::remove_pointer_t<std::remove_reference_t<T>>>)
		inline uniptr_t(T _ptr) noexcept
		{
			union _type{ decltype(_ptr) raw; void* ptr; };
			this->ptr = _type{ .raw{ _ptr } }.ptr;
		}
		
		inline uniptr_t(std::integral auto _ptr) noexcept
		{
			this->ptr = reinterpret_cast<void*>(static_cast<uintptr_t>(_ptr));
		}

		inline auto operator==(std::nullptr_t) noexcept -> bool 
		{
			return this->ptr == nullptr;
		}

		inline auto operator!=(std::nullptr_t) noexcept -> bool 
		{
			return this->ptr != nullptr;
		}

		inline auto operator==(xpatch::uniptr_t _ptr) noexcept -> bool
		{
			return this->ptr == _ptr.ptr;
		}

		inline auto operator!=(xpatch::uniptr_t _ptr) noexcept -> bool
		{
			return this->ptr != _ptr.ptr;
		}

		inline auto operator+(xpatch::uniptr_t _ptr) const noexcept -> xpatch::uniptr_t
		{
			return xpatch::uniptr_t{ this->uintptr + _ptr.uintptr };
		}

		inline auto operator-(xpatch::uniptr_t _ptr) const noexcept -> xpatch::uniptr_t
		{
			return xpatch::uniptr_t{ this->uintptr - _ptr.uintptr };
		}

		inline auto operator+=(xpatch::uniptr_t _ptr) noexcept -> xpatch::uniptr_t&
		{
			this->uintptr += _ptr.uintptr;
			return *this;
		}

		inline auto operator-=(xpatch::uniptr_t _ptr) noexcept -> xpatch::uniptr_t&
		{
			this->uintptr -= _ptr.uintptr;
			return *this;
		}
	};

	#pragma pack(push, 1)
	template<class T>
	struct backup 
	{
		static constexpr inline size_t size{ sizeof(T) };
		uniptr_t ptr{};
		union
		{
			T raw;
			std::uint8_t data[size]{};
		};
	};
	#pragma pack(pop)

	#pragma pack(push, 1)
	struct jmp
	{
		std::uint8_t _jmp{ 0xE9 };
		std::uintptr_t     addr{};
	};
	#pragma pack(pop)

	#pragma pack(push, 1)
	struct jmp_x64
	{
		std::uint8_t  _push { 0x68 };
		std::uint32_t low   {};
		std::uint8_t  _mov[4]{ 0xC7, 0x44, 0x24, 0x04 };
		std::uint32_t high  {};
		std::uint8_t  _ret  { 0xC3 };
	};
	#pragma pack(pop)

	#pragma pack(push, 1)
    struct call
    {
        std::uint8_t _call{ 0xE8 };
        std::uintptr_t      addr{};
    };
    #pragma pack(pop)

	#pragma pack(push, 1)
    struct call_x64
    {
        std::uint8_t   _mov_r11 [2]{ 0x49, 0xBB };
        std::uintptr_t addr{};
        std::uint8_t   _call_r11[2]{ 0xFF, 0xD3 };
    };
    #pragma pack(pop)

	#if INTPTR_MAX == INT64_MAX
	using jmp_backup  = xpatch::backup<xpatch::jmp_x64>;
	using call_backup = xpatch::backup<xpatch::call_x64>;
	#else
	using jmp_backup  = xpatch::backup<xpatch::jmp>;
	using call_backup = xpatch::backup<xpatch::call>;
	#endif

	namespace mem 
	{
		enum protect_t
		{
			inv = 0x00,
			na  = 0x01,
			r   = 0x02,
			rw  = 0x04,
			wc  = 0x08,
			x   = 0x10,
			xr  = 0x20,
			xrw = 0x40,
			xwc = 0x80,
			invalid           = 0x00,
			noaccess          = 0x01,
			readonly          = 0x02,
			readwrite         = 0x04,
			writecopy         = 0x08,
			execute           = 0x10,
			execute_read      = 0x20,
			execute_readwrite = 0x40,
			execute_writecopy = 0x80,
		};

		extern auto   flush(xpatch::uniptr_t ptr, std::size_t size) noexcept -> bool;
		extern auto protect(uniptr_t ptr, std::size_t size, mem::protect_t _protect) noexcept -> mem::protect_t;
		extern auto   write(xpatch::uniptr_t ptr, const void* buffer, std::size_t size, void* backup = nullptr) noexcept -> bool;
		extern auto    read(xpatch::uniptr_t ptr, void* buffer, std::size_t size) noexcept -> bool;
	}

	extern auto  jmp_write(xpatch::uniptr_t org, xpatch::uniptr_t tar, xpatch::jmp_backup*  backup = nullptr) noexcept -> bool;
	extern auto call_write(xpatch::uniptr_t org, xpatch::uniptr_t tar, xpatch::call_backup* backup = nullptr) noexcept -> bool;
}

namespace xmem = xpatch::mem;