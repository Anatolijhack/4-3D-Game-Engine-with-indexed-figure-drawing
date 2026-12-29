#pragma once
#include <Windows.h>
#include <stdexcept>
#include <string>
#include <dxgi1_6.h>
#pragma comment(lib,"dxgi.lib")
inline void GetAssetsPath(_Out_writes_(pathSize) WCHAR* path, UINT pathSize)
{
	if (path == nullptr) throw std::exception();

	DWORD size = GetModuleFileName(nullptr, path, pathSize);
	if(size == 0 || pathSize == 0)
		throw std::exception();

    WCHAR* lastSlash = wcsrchr(path, L'\\');
	if (lastSlash != nullptr)
		*(lastSlash + 1) = L'\0';
}
class IDX
{
public:
	IDX(UINT width, UINT height, std::wstring name);
	virtual ~IDX() = default;

	virtual void OnInit();
	virtual void OnUpdate();
	virtual void OnRender();
	virtual void OnDestroy();
	int GetWidth() const { return width; }
	int GetHeight() const { return height; }
	const WCHAR* GetName() const { return name.c_str(); }
	std::wstring GetAssettsFullPath(LPCWSTR assetname);
protected:
	
	int width = 0;
	int height = 0;
	std::wstring name; 
	std::wstring assetsPath;
	float aspectRatio;
	bool m_useWarpAdapter;
	void GetHArdwareAdapter(_In_ IDXGIFactory1* pFactory, _Outptr_opt_result_maybenull_ IDXGIAdapter1** ppAdapter, bool requestHighPerfornceAdapter = false);

};