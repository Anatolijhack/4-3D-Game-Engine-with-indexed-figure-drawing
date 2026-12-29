#pragma once
#include "IDX.h"
#include <d3d12.h>
#include <wrl.h>
#include "d3dx12.h"
#include <DirectXMath.h>
#include <vector>
#pragma comment(lib,"d3d12.lib")

class Game : public IDX
{
public:
	Game(UINT width, UINT height, std::wstring name);
	virtual void OnRender();
	virtual void OnUpdate();
	virtual void OnInit();
	virtual void OnDestroy();
private:
	static const UINT FrameCount = 2; //Количество кадров
	static const UINT TextureWidth = 256;
	static const UINT TextureHeight = 256;
	static const UINT TexturePizelSize = 4;
	struct Vertex
	{
		DirectX::XMFLOAT3 position;
		DirectX::XMFLOAT4 color;    // 16 байт, смещение 12
		DirectX::XMFLOAT2 uv;
	};

	//Pipeline Value
	CD3DX12_VIEWPORT m_vieport;//Область отображения
	CD3DX12_RECT m_scissorRect;//Ограничивание область рисования
	Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;//Переключает буферы кадров
	Microsoft::WRL::ComPtr<ID3D12Device> my_device;//Cоздает ресурсы GPU
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;//Отдвет  команды GPU
	Microsoft::WRL::ComPtr<ID3D12Resource> m_renderBuffers[FrameCount];//Буферы для рисования (Задний буфер и отобрадаемый)
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;//Хранит дескрипторы RTV(Говорят как использовать ресурс видеокарте)
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_srvHeap;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_commandAlocator;//Хранит коменды для GPU
	Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;//Определяет доступ шейдеров к ресурсам
	Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineState;//Настройка отрисовки  графики
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;//Cпаисок команд для GPU
	Microsoft::WRL::ComPtr<ID3D12Resource> m_texture;
	UINT m_rtvDescriptorHeapSize;//Размер десмкриора RTV

	//App Resource
	Microsoft::WRL::ComPtr<ID3D12Resource> m_vertexBuffer;//Хранит вершиины
	D3D12_VERTEX_BUFFER_VIEW m_vertexBufferViews;//Описывает m_vertexBuffer


	//Sync Object
	UINT m_frameIndex;//Номер текущего кадра
	HANDLE m_fenceEvent;//Событие ожидания GPU
	Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;//Синхронизация CPU и GPU
	UINT64 m_fenceValue;//номер ожидаемого сигнала синхронизации GPU.

	void LoadPipeline();//Создаёт основные объекты DirectX
	void LoadAssets();//Создаёт ресурсы (вершины, шейдеры и т. д.)
	void PopulateCommandList();//Записывает команды для рисования
	void WaitForPreviousFrame(); //Ждёт, пока GPU закончит предыдущую работу
	std::vector<UINT8> GetTextureData();

};