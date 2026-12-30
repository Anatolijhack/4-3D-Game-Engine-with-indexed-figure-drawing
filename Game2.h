#pragma once
#include "IDX.h"
#include <wrl.h>
#include <d3d12.h>
#include "Window.h"
#include <vector>
#include <DirectXMath.h>
#pragma comment(lib,"d3d12.lib")

class Game2 : public IDX
{
public:
	Game2(UINT width, UINT height, std::wstring name);
	virtual void OnInit();//Инициализация сцеены + загрузка GPU системы
	virtual void OnRender();//Обновление изображения в приложении
	virtual void OnDestroy();//Закрытие игры(коректное)
	virtual void OnUpdate();//За обновление логики игры
   
private:
	struct Vertex
	{
		DirectX::XMFLOAT3 position;    // 16 байт, смещение 12
		DirectX::XMFLOAT2 uv;
		DirectX::XMFLOAT4 color = { 0, 1, 0, 1 };
	};

	struct Shape
	{
		UINT firstIndex;
		UINT IndexCount;
		UINT  baseVertex;
		float cx, cy;   
	};
	struct Particle { float x, y, vx, vy, life, maxLife, size, z; };
	D3D12_VIEWPORT m_vievPort;
	D3D12_RECT m_scesorRect;
	static const UINT FrameCount = 2;
	static const UINT TextureWidth = 256;
	static const UINT TextureHeight = 256;
	static const UINT TexturePizelSize = 4;
	static const UINT MaxParticles = 1000;
	//Pipeline Value
	Microsoft::WRL::ComPtr<ID3D12Device> m_device;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineState;
	Microsoft::WRL::ComPtr<IDXGISwapChain3> m_swapChain;
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_commandAllocator;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_srvHeap;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_dsvHeap;
	Microsoft::WRL::ComPtr<ID3D12Resource> m_renderBuffers[FrameCount];
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
	Microsoft::WRL::ComPtr<ID3D12Resource> m_depthBuffer;
	UINT m_rtvDescriptorHeapSize;
	UINT m_srvDescriptorHeapSize;
	UINT m_VertexCount;
	UINT m_indexCount;
	std::vector<Shape> m_shapes;
	//App Resorce
	Microsoft::WRL::ComPtr<ID3D12Resource> m_vertexBuffer;
	Microsoft::WRL::ComPtr<ID3D12Resource> m_indexBuffer;
	D3D12_VERTEX_BUFFER_VIEW m_verteBufferView;
	D3D12_INDEX_BUFFER_VIEW m_indexBufferView;
	Microsoft::WRL::ComPtr<ID3D12Resource2> m_texture;
	//Для частиц
	Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pipelineStateGlow;
	Microsoft::WRL::ComPtr<ID3D12Resource> m_particleBuffer;
	D3D12_VERTEX_BUFFER_VIEW m_particleBufferView;
	void* pParticleDataBegin = nullptr;
	UINT m_particleVertexCount = 0;
	std::vector<Particle> m_particles;
	float m_spawnAccum = 0.0f;
	void UpdateParticles(float dt);

	
	

	


	//Sync Resurce
	HANDLE m_fenceEvent; 
	UINT m_frameIndex;
	Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;
	UINT64 m_fenceValue;


	void LoadPipeline(); 
	void LoadAssets();
	void PopulateCommandList();
	void WaitForPreviusFrame();
	std::vector<UINT8> GetTextureData();



};