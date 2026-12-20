#include <iostream>
#include <windows.h>
#include <xpatch.hpp>

namespace xpatch
{
	auto mem::flush(xpatch::uniptr_t ptr, std::size_t size) noexcept -> bool 
	{
		const BOOL result{ ::FlushInstructionCache(::GetCurrentProcess(), ptr.ptr, size) };
		return static_cast<bool>(result);
	}

	auto mem::protect(uniptr_t ptr, std::size_t size, mem::protect_t _protect) noexcept -> mem::protect_t
	{
		DWORD old_protect{};
		if (::VirtualProtect(ptr.ptr, size, static_cast<DWORD>(_protect), &old_protect) != FALSE)
		{
			return static_cast<mem::protect_t>(old_protect);
		}
		return mem::invalid;
	}

	auto mem::write(xpatch::uniptr_t ptr, const void* buffer, std::size_t size, void* backup) noexcept -> bool
	{
		DWORD  protect{};
		SIZE_T written{};
		if (::VirtualProtect(ptr.ptr, size, PAGE_EXECUTE_READWRITE, &protect))
		{
			if (backup != nullptr) 
			{
				SIZE_T read{};
				::ReadProcessMemory(INVALID_HANDLE_VALUE, ptr.ptr, backup, size, &read);
			}
			::WriteProcessMemory(INVALID_HANDLE_VALUE, ptr.ptr, buffer, size, &written);
			::FlushInstructionCache(::GetCurrentProcess(), ptr.ptr, size);
			::VirtualProtect(ptr.ptr, size, protect, &protect);
			return size == written;
		}
		return false;
	}

	auto mem::read(xpatch::uniptr_t ptr, void* buffer, std::size_t size) noexcept -> bool
	{
		DWORD protect{};
		SIZE_T   read{};
		if (::VirtualProtect(ptr.ptr, size, PAGE_READONLY, &protect))
		{
			::ReadProcessMemory(INVALID_HANDLE_VALUE, ptr.ptr, buffer, size, &read);
			::VirtualProtect(ptr.ptr, size, protect, &protect);
			return size == read;
		}
		return false;
	}

	auto jmp_write(xpatch::uniptr_t org, xpatch::uniptr_t tar, xpatch::jmp_backup* backup) noexcept -> bool
	{
		if (backup != nullptr) 
		{
			backup->ptr = org;
		}
		if constexpr (sizeof(void*) == 4)
		{
			xpatch::jmp jmp{ .addr{ tar.uintptr - org.uintptr - 5 } };
			return mem::write(org, &jmp, sizeof(xpatch::jmp), backup);
		}
		else if constexpr (sizeof(void*) == 8)
		{
			xpatch::jmp_x64 jmp_x64
			{
				.low = static_cast<uint32_t>(tar.uintptr),
				.high = static_cast<uint32_t>(tar.uintptr >> 32)
			};
			return mem::write(org, &jmp_x64, sizeof(xpatch::jmp_x64), &backup->data);
		} 
		else 
		{
			return false;
		}
	}

	auto call_write(xpatch::uniptr_t org, xpatch::uniptr_t tar, xpatch::call_backup* backup) noexcept -> bool
	{
		if (backup != nullptr)
		{
			backup->ptr = org;
		}

		if constexpr (sizeof(void*) == 4)
		{
			xpatch::call call{ .addr{ tar.uintptr - org.uintptr - 5 } };
			return mem::write(org, &call, sizeof(xpatch::call), backup);
		}
		else if constexpr ((sizeof(void*) == 8))
		{
			xpatch::call_x64 call{ .addr{ tar.uintptr } };
			return mem::write(org, &call, sizeof(xpatch::call_x64), backup);
		}
		else 
		{
			return false;
		}
	}
}