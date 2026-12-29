#include "IDX.h"
#include "wrl.h"
#include <d3d12.h>
#pragma comment(lib,"d3d12.lib")
IDX::IDX(UINT width, UINT height, std::wstring name) : width(width) ,height(height),name(name) ,m_useWarpAdapter(true)
{
	aspectRatio = (float)width / (float)height;
	WCHAR AssetsPath[512];
	GetAssetsPath(AssetsPath, _countof(AssetsPath));

	assetsPath = AssetsPath;
}
void IDX::OnInit()
{
}
void IDX::OnUpdate()
{
}
void IDX::OnRender()
{
}
void IDX::OnDestroy()
{
}
_Use_decl_annotations_
void IDX::GetHArdwareAdapter(IDXGIFactory1* pFactory, IDXGIAdapter1** ppAdapter, bool requestHighPerfornceAdapter)
{
	if (ppAdapter == nullptr) return;
	*ppAdapter = nullptr;

	Microsoft::WRL::ComPtr<IDXGIFactory6> factory6;
	Microsoft::WRL::ComPtr<IDXGIFactory4> factory4;
	Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;

	if (SUCCEEDED(pFactory->QueryInterface(IID_PPV_ARGS(&factory6))))
	{
		for (UINT adapterIndex = 0; factory6->EnumAdapterByGpuPreference(adapterIndex, requestHighPerfornceAdapter == true ? DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE : DXGI_GPU_PREFERENCE_UNSPECIFIED
			, IID_PPV_ARGS(&adapter)); ++adapterIndex)
		{
			DXGI_ADAPTER_DESC1 desc1;
			adapter->GetDesc1(&desc1);
			if (desc1.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
			if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr)))
			{
				break;
			}
		}
	}
	if (adapter.Get() == nullptr)
	{
		for (UINT adapterIndex = 0; pFactory->EnumAdapters1(adapterIndex,&adapter); ++adapterIndex)
		{
			DXGI_ADAPTER_DESC1 desc1;
			adapter->GetDesc1(&desc1);
			if (desc1.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
			if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr)))
			{
				break;
			}
		}
	}
	if(adapter.Get() == nullptr && m_useWarpAdapter)
	{
		if (SUCCEEDED(pFactory->QueryInterface(IID_PPV_ARGS(&factory4))))
		{
			factory4->EnumWarpAdapter(IID_PPV_ARGS(&adapter));
		}
	}
	*ppAdapter = adapter.Detach();
}
std::wstring IDX::GetAssettsFullPath(LPCWSTR assetname)
{
	return assetsPath + assetname;
}

