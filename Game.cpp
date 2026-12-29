#include "Game.h"
#include "Window.h"

#include <vector>
#include <d3dcompiler.h>
#pragma comment(lib,"d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

Game::Game(UINT width, UINT height, std::wstring name) : IDX(width, height, name), m_frameIndex(0),
m_vieport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)), m_scissorRect(0, 0, static_cast<LONG>(width), static_cast<LONG>(height)),
m_rtvDescriptorHeapSize(0)
{
	
}

void Game::OnRender()
{
	PopulateCommandList();
	ID3D12CommandList* pcommandList[] = { m_commandList.Get() };

	m_commandQueue->ExecuteCommandLists(_countof(pcommandList), pcommandList);

	m_swapChain->Present(1, 0);

	WaitForPreviousFrame();
}

void Game::OnUpdate()
{

}

void Game::OnInit()
{
	LoadPipeline();
	LoadAssets();
}
void Game::OnDestroy()
{
	WaitForPreviousFrame();
	CloseHandle(m_fenceEvent);
}

void Game::LoadPipeline()
{
	UINT dxgiFactoryFlag = 0;

	Microsoft::WRL::ComPtr<IDXGIFactory4> factory1;
	CreateDXGIFactory2(0, IID_PPV_ARGS(&factory1));
	Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
	GetHArdwareAdapter(factory1.Get(), &adapter);
	D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&my_device));

	D3D12_COMMAND_QUEUE_DESC queuedesc = {};
	queuedesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	queuedesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

	my_device->CreateCommandQueue(
		&queuedesc,
		IID_PPV_ARGS(&m_commandQueue)
	);

	DXGI_SWAP_CHAIN_DESC1 swapchain1 = {};
	swapchain1.BufferCount = FrameCount;
	swapchain1.Width = GetWidth();
	swapchain1.Height = GetHeight();
	swapchain1.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	swapchain1.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapchain1.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapchain1.SampleDesc.Count = 1;


	Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;
	factory1->CreateSwapChainForHwnd(m_commandQueue.Get(), Window::GetHwnd(), &swapchain1, nullptr, nullptr, &swapChain);
	factory1->MakeWindowAssociation(Window::GetHwnd(), 0);
	swapChain.As(&m_swapChain);
	m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();

	{ 

		D3D12_DESCRIPTOR_HEAP_DESC rtvDescriptor = {};
		rtvDescriptor.NumDescriptors = FrameCount;
		rtvDescriptor.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		rtvDescriptor.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		my_device->CreateDescriptorHeap(&rtvDescriptor, IID_PPV_ARGS(&m_rtvHeap));

		D3D12_DESCRIPTOR_HEAP_DESC stvDescriptor = {};
		stvDescriptor.NumDescriptors = 1;
		stvDescriptor.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		stvDescriptor.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		my_device->CreateDescriptorHeap(&stvDescriptor, IID_PPV_ARGS(&m_srvHeap));

		m_rtvDescriptorHeapSize = my_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	}

	{
		CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart());

		for (int frame = 0; frame < FrameCount; frame++)
		{
			m_swapChain->GetBuffer(frame, IID_PPV_ARGS(&m_renderBuffers[frame]));
			my_device->CreateRenderTargetView(m_renderBuffers[frame].Get(), nullptr, rtvHandle);
			rtvHandle.Offset(1, m_rtvDescriptorHeapSize);
		}
	}
	my_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAlocator));
}

void Game::LoadAssets()
{
	//Root Signature
	{
		// Структура для вопроса «какую версию root signature поддерживает драйвер?»
		D3D12_FEATURE_DATA_ROOT_SIGNATURE featureData = {};
		// Сначала спрашиваем про версию 1.1
		featureData.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_1;
		// Проверяем поддержку, при неудаче откатываемся на 1.0
		if (FAILED(my_device->CheckFeatureSupport(D3D12_FEATURE_ROOT_SIGNATURE, &featureData, sizeof(featureData))))
			featureData.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_0;

		// Массив из одного диапазона дескрипторов
		CD3DX12_DESCRIPTOR_RANGE1 range[1];
		// Тип SRV, 1 штука, регистр t0, space0; данные не меняются, пока их читают
		range[0].Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC);

		// Массив из одного параметра
		CD3DX12_ROOT_PARAMETER1 rootParameters[1];
		// Параметр 0: таблица из этого диапазона, видна только пиксельному шейдеру
		rootParameters[0].InitAsDescriptorTable(1, &range[0], D3D12_SHADER_VISIBILITY_PIXEL);

		// Описание сэмплера: правила чтения текстуры
		D3D12_STATIC_SAMPLER_DESC sampler = {};
		// Берём ближайший тексель, без сглаживания
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
		// За краями по U, V, W возвращать цвет границы
		sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
		sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
		sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
		// Без смещения выбора mip-уровня
		sampler.MipLODBias = 0;
		// Нужно только для анизотропной фильтрации, здесь не используется
		sampler.MaxAnisotropy = 0;
		// Нужно только для сэмплеров сравнения (тени), здесь не используется
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
		// Цвет границы: прозрачный чёрный
		sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
		// Разрешённый диапазон mip-уровней: от 0 без ограничения сверху
		sampler.MinLOD = 0.0f;
		sampler.MaxLOD = D3D12_FLOAT32_MAX;
		// Регистр не задан, значит 0, то есть s0. Виден пиксельному шейдеру
		sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		// Общее описание root signature
		CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC rootSignatureDescriptor;
		// 1 параметр, 1 сэмплер, разрешаем использовать вершинный input layout
		rootSignatureDescriptor.Init_1_1(_countof(rootParameters), rootParameters, 1, &sampler, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

		// Буфер для результата и буфер для текста ошибки
		Microsoft::WRL::ComPtr<ID3DBlob> signature;
		Microsoft::WRL::ComPtr<ID3DBlob> error;
		// Превращаем описание в набор байтов
		D3DX12SerializeVersionedRootSignature(&rootSignatureDescriptor, featureData.HighestVersion, &signature, &error);
		// Из байтов создаём объект root signature
		my_device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature));
	}
	//Create the Pipeline state :compiling and loading shaders
	{
		Microsoft::WRL::ComPtr<ID3DBlob> vertexShader;
		Microsoft::WRL::ComPtr<ID3DBlob> pixelShader;
#if  defined(_DEBUG)
		UINT compilerFlags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
		UINT compilerFlags = 0;
#endif
		Microsoft::WRL::ComPtr<ID3DBlob> errors;

		HRESULT hr;

		hr = D3DCompileFromFile(
			GetAssettsFullPath(L"shader.hlsl").c_str(),
			nullptr,
			nullptr,
			"PSMain",
			"ps_5_0",
			compilerFlags,
			0,
			&pixelShader,
			&errors
		);

		if (FAILED(hr))
		{
			if (errors)
				OutputDebugStringA((char*)errors->GetBufferPointer());

			throw std::runtime_error("Pixel Shader compilation failed");
		}

		errors.Reset();

		hr = D3DCompileFromFile(
			GetAssettsFullPath(L"shader.hlsl").c_str(),
			nullptr,
			nullptr,
			"VSMain",
			"vs_5_0",
			compilerFlags,
			0,
			&vertexShader,
			&errors
		);

		if (FAILED(hr))
		{
			if (errors)
				OutputDebugStringA((char*)errors->GetBufferPointer());

			throw std::runtime_error("Vertex Shader compilation failed");
		}
		D3D12_INPUT_ELEMENT_DESC inputElements[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 28, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
		};

		// Настройка графического конвейера (PSO):
        // задаём входные данные вершин, шейдеры, растеризацию,
        // смешивание цветов и параметры вывода изображения.
        // Создаём PSO для последующего использования при отрисовке.
		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescriptor = {};
		psoDescriptor.InputLayout = { inputElements, _countof(inputElements) };
		psoDescriptor.pRootSignature = m_rootSignature.Get();
		psoDescriptor.VS = CD3DX12_SHADER_BYTECODE(vertexShader.Get());
		psoDescriptor.PS = CD3DX12_SHADER_BYTECODE(pixelShader.Get());
		psoDescriptor.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
		psoDescriptor.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
		psoDescriptor.DepthStencilState.DepthEnable = FALSE;
		psoDescriptor.DepthStencilState.StencilEnable = FALSE;
		psoDescriptor.SampleMask = UINT_MAX;
		psoDescriptor.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		psoDescriptor.NumRenderTargets = 1;
		psoDescriptor.RTVFormats[0] = DXGI_FORMAT_B8G8R8A8_UNORM;
		psoDescriptor.SampleDesc.Count = 1;
		my_device->CreateGraphicsPipelineState(&psoDescriptor, IID_PPV_ARGS(&m_pipelineState));
	}

	//Create Command Last
	my_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,m_commandAlocator.Get(), m_pipelineState.Get(), IID_PPV_ARGS(&m_commandList));

	


	//Vertex Buffer
	{
		Vertex triangleVertices[] =
		{
			{{ 0.0f,   0.25f * aspectRatio, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}, {0.5f, 0.0f}},
            {{ 0.25f, -0.25f * aspectRatio, 0.0f}, {0.0f, 1.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
            {{-0.25f, -0.25f * aspectRatio, 0.0f}, {0.0f, 0.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
		};
		const UINT vertexbuffer = sizeof(triangleVertices);

		D3D12_HEAP_PROPERTIES heapProperties = {};
		heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;

		CD3DX12_RESOURCE_DESC resurceDescriptor = CD3DX12_RESOURCE_DESC::Buffer(vertexbuffer);

		my_device->CreateCommittedResource(&heapProperties, D3D12_HEAP_FLAG_NONE, &resurceDescriptor, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_vertexBuffer));
		UINT* pDataVertex;
		CD3DX12_RANGE readRange(0, 0);
		m_vertexBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pDataVertex));
		memcpy(pDataVertex, triangleVertices, sizeof(triangleVertices));
		m_vertexBuffer->Unmap(0, nullptr);

		m_vertexBufferViews.BufferLocation = m_vertexBuffer->GetGPUVirtualAddress();
		m_vertexBufferViews.StrideInBytes = sizeof(Vertex);
		m_vertexBufferViews.SizeInBytes = vertexbuffer;

	}
	Microsoft::WRL::ComPtr<ID3D12Resource> textureUploadHeap;
	{
		// Описание текстуры
		D3D12_RESOURCE_DESC textureDescriptor = {};
		// Один mip-уровень, только оригинал
		textureDescriptor.MipLevels = 1;
		// 4 байта на пиксель: R, G, B, A
		textureDescriptor.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		// Размеры в пикселях
		textureDescriptor.Width = TextureWidth;
		textureDescriptor.Height = TextureHeight;
		// Особых возможностей не нужно
		textureDescriptor.Flags = D3D12_RESOURCE_FLAG_NONE;
		// Одна текстура, не массив
		textureDescriptor.DepthOrArraySize = 1;
		// Без мультисэмплинга
		textureDescriptor.SampleDesc.Count = 1;
		textureDescriptor.SampleDesc.Quality = 0;
		// Двумерная
		textureDescriptor.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;

		// DEFAULT: видеопамять, CPU напрямую не пишет
		CD3DX12_HEAP_PROPERTIES defaultHeapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
		// Создаём текстуру, готовую принять копию
		my_device->CreateCommittedResource(&defaultHeapProps, D3D12_HEAP_FLAG_NONE, &textureDescriptor, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_texture));

		// Сколько байт нужно промежуточному буферу (с учётом выравнивания)
		const UINT64 uploadBufferSize = GetRequiredIntermediateSize(m_texture.Get(), 0, 1);
		// Описание буфера такого размера
		CD3DX12_RESOURCE_DESC bufferDest = CD3DX12_RESOURCE_DESC::Buffer((uploadBufferSize));
		// UPLOAD: память, куда CPU может писать
		CD3DX12_HEAP_PROPERTIES uploadHeapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
		// Создаём промежуточный буфер
		my_device->CreateCommittedResource(&uploadHeapProps, D3D12_HEAP_FLAG_NONE, &bufferDest, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&textureUploadHeap));

		// Генерируем пиксели шахматки
		std::vector<UINT8> texture = GetTextureData();
		// Описание исходных данных
		D3D12_SUBRESOURCE_DATA textureData = {};
		// Где лежат пиксели
		textureData.pData = texture.data();
		// Байт в одной строке
		textureData.RowPitch = TextureWidth * TexturePizelSize;
		// Байт во всей картинке
		textureData.SlicePitch = textureData.RowPitch * TextureHeight;
		// CPU копирует в буфер, в список пишется команда «буфер → текстура»
		UpdateSubresources(m_commandList.Get(), m_texture.Get(), textureUploadHeap.Get(), 0, 0, 1, &textureData);

		// Барьер: из «приёмник копии» в «читает пиксельный шейдер»
		CD3DX12_RESOURCE_BARRIER transitionBarrier = CD3DX12_RESOURCE_BARRIER::Transition(m_texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		// Записываем барьер в список
		m_commandList->ResourceBarrier(1, &transitionBarrier);

		// Описание SRV: как шейдеру смотреть на текстуру
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDescriptor = {};
		// Каналы RGBA без перестановки
		srvDescriptor.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		// Формат как у текстуры
		srvDescriptor.Format = textureDescriptor.Format;
		// Это 2D-текстура
		srvDescriptor.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		// С одним mip-уровнем
		srvDescriptor.Texture2D.MipLevels = 1;
		// Кладём дескриптор в начало SRV-кучи
		my_device->CreateShaderResourceView(m_texture.Get(), &srvDescriptor, m_srvHeap->GetCPUDescriptorHandleForHeapStart());
	}

	m_commandList->Close();
	ID3D12CommandList* ppCommandList[] = { m_commandList.Get() };;
	m_commandQueue->ExecuteCommandLists(_countof(ppCommandList), ppCommandList);


	{
		my_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence));
		m_fenceValue = 1;

		m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		if (m_fenceEvent == nullptr)
		{
			throw std::runtime_error("CreateEvent failed");
		}

		WaitForPreviousFrame();
	}

}

void Game::PopulateCommandList()
{ 
	m_commandAlocator->Reset();
	m_commandList->Reset(m_commandAlocator.Get(), m_pipelineState.Get());
	m_commandList->SetGraphicsRootSignature(m_rootSignature.Get());
	ID3D12DescriptorHeap* ppHeaps[] = { m_srvHeap.Get() };
	m_commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);
	m_commandList->SetGraphicsRootDescriptorTable(0, m_srvHeap->GetGPUDescriptorHandleForHeapStart());
	m_commandList->RSSetViewports(1, &m_vieport);
	m_commandList->RSSetScissorRects(1, &m_scissorRect);

	CD3DX12_RESOURCE_BARRIER transitionBarrier =
		CD3DX12_RESOURCE_BARRIER::Transition(m_renderBuffers[m_frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);

	m_commandList->ResourceBarrier(1, &transitionBarrier);

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(
		m_rtvHeap->GetCPUDescriptorHandleForHeapStart(),
		m_frameIndex,
		m_rtvDescriptorHeapSize);

	m_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

	const float bgClearColor[] = { 0.1f,0.1f,0.1f,0.1f };

	m_commandList->ClearRenderTargetView(
		rtvHandle,
		bgClearColor,
		0,
		nullptr);

	m_commandList->IASetPrimitiveTopology(
		D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	m_commandList->IASetVertexBuffers(
		0,
		1,
		&m_vertexBufferViews);

	m_commandList->DrawInstanced(3, 1, 0, 0);

	CD3DX12_RESOURCE_BARRIER transitionBarrier2 =
		CD3DX12_RESOURCE_BARRIER::Transition(
			m_renderBuffers[m_frameIndex].Get(),
			D3D12_RESOURCE_STATE_RENDER_TARGET,
			D3D12_RESOURCE_STATE_PRESENT
		);

	m_commandList->ResourceBarrier(1, &transitionBarrier2);

	m_commandList->Close();

}

void Game::WaitForPreviousFrame()
{
	const UINT64 fence = m_fenceValue;
	m_commandQueue->Signal(m_fence.Get(), fence);
	++m_fenceValue;

	if (m_fence->GetCompletedValue() < fence)
	{
		m_fence->SetEventOnCompletion(fence, m_fenceEvent);
		WaitForSingleObject(m_fenceEvent, INFINITE);
	}

	m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
}

std::vector<UINT8> Game::GetTextureData()
{
	const UINT rowPich = TextureWidth * TexturePizelSize;
	const UINT cellPitch = (rowPich >> 4) ? (rowPich >> 4) : TexturePizelSize;
	const UINT cellHeight = (TextureHeight >> 4) ? (TextureHeight >> 4) : 1;
	const UINT textureSize = rowPich * TextureHeight;

	std::vector<UINT8> data(textureSize);
	UINT8* pData = &data[0];

	for (UINT index = 0; index < textureSize; index += TexturePizelSize)
	{
		UINT x = index % rowPich;
		UINT y = index / rowPich;
		UINT j = y / cellHeight;
		UINT i = x / cellPitch;

		if (i % 2 == j % 2)
		{
			pData[index] = 0xff; // R
			pData[index + 1] = 0x00; // G
			pData[index + 2] = 0x00; // B
			//A
			pData[index + 3] = 0xff;
		}
		//White cell
		else
		{
			// R
			pData[index] = 0xff;
			//G
			pData[index + 1] = 0xff;
			//B
			pData[index + 2] = 0xff;
			//A
			pData[index + 3] = 0xff;
		}
	}

	return data;
}

