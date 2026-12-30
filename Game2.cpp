#include "Game2.h"
#include "d3dx12.h"
#include <d3dcompiler.h>
#include <vector>
#pragma comment(lib,"d3dcompiler.lib")
static float Rnd(float a, float b)
{
	return a + (b - a) * (rand() / (float)RAND_MAX);
}
void Game2::UpdateParticles(float dt)
{
	//появление
	const float emitX = 0.0f;
	const float emitY = -0.5f;
	const float rate = 120.0f;

	m_spawnAccum += dt * rate;
	while (m_spawnAccum >= 1.0f && m_particles.size() < MaxParticles)
	{
		m_spawnAccum -= 1.0f;
		Particle p = {};
		p.x = emitX + Rnd(-0.05f, 0.05f);
		p.y = emitY;
		p.z = Rnd(0.2f, 0.8f);
		p.vx = Rnd(-0.08f, 0.08f);//Небольшой разброс по x
		p.vy = Rnd(0.25f, 0.55f); //Верх
		p.maxLife = p.life = Rnd(0.8f, 1.6f);
		p.size = Rnd(0.02f, 0.05f);
		m_particles.push_back(p);
	}
	if (m_spawnAccum > 1.0f)
	{
		m_spawnAccum = 0.0f;
	}
	for (int i = 0; i < m_particles.size();)
	{
		Particle& p = m_particles[i];
		p.life -= dt;
		if (p.life <= 0.0f)
		{
			p = m_particles.back();
			m_particles.pop_back();
			continue;
		}
		p.x += p.vx * dt;
		p.y += p.vy * dt;
		i++;
	}
	//cборка вершмн

	Vertex* v = reinterpret_cast<Vertex*>(pParticleDataBegin);
	m_particleVertexCount = 0;
	for (const auto& p : m_particles)
	{
		float k = 1.2f - p.z;
		float t = p.life / p.maxLife;
		float s = p.size * (0.4f + 0.6f * t) * (0.4f + k);
		DirectX::XMFLOAT4 col = { 1.0f, 0.2f + 0.6f * t, 0.1f * t, t };
		col.w *= k;

		float x0 = p.x - s, x1 = p.x + s;
		float y0 = (p.y - s) * aspectRatio, y1 = (p.y + s) * aspectRatio;

		Vertex q[6] =
		{
			{ {x0, y1, 0.0f}, {0.0f, 0.0f}, col },
			{ {x1, y1, 0.0f}, {1.0f, 0.0f}, col },
			{ {x1, y0, 0.0f}, {1.0f, 1.0f}, col },
			{ {x0, y1, 0.0f}, {0.0f, 0.0f}, col },
			{ {x1, y0, 0.0f}, {1.0f, 1.0f}, col },
			{ {x0, y0, 0.0f}, {0.0f, 1.0f}, col },
		};
		memcpy(v + m_particleVertexCount, q, sizeof(q));
		m_particleVertexCount += 6;

	}
}
Game2::Game2(UINT width, UINT height, std::wstring name) : IDX(width, height,name),m_frameIndex(0),
m_vievPort{ 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height) }, m_scesorRect{ 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) },
m_rtvDescriptorHeapSize(0)
{
}

void Game2::OnInit()
{
	LoadPipeline();
	LoadAssets();
}

void Game2::OnRender()
{
	PopulateCommandList();

	ID3D12CommandList* pCommands[] = { m_commandList.Get() };

	m_commandQueue->ExecuteCommandLists(_countof(pCommands), pCommands);

	m_swapChain->Present(1, 0);

	WaitForPreviusFrame();
}

void Game2::OnDestroy()
{
	WaitForPreviusFrame();
	CloseHandle(m_fenceEvent);
}

void Game2::OnUpdate()
{
	UpdateParticles(1.0f / 180.0f);
}
std::vector<UINT8> Game2::GetTextureData()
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

void Game2::LoadPipeline()
{
	Microsoft::WRL::ComPtr<IDXGIFactory4> factory4;
	Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
	CreateDXGIFactory2(0, IID_PPV_ARGS(&factory4));
	GetHArdwareAdapter(factory4.Get(), &adapter, true);

	D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device));

	D3D12_COMMAND_QUEUE_DESC queueDesc = {};

	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

	m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_commandQueue));

	DXGI_SWAP_CHAIN_DESC1 swapchain1 = {};
	swapchain1.BufferCount = FrameCount;
	swapchain1.Width = GetWidth();
	swapchain1.Height = GetHeight();
	swapchain1.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	swapchain1.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapchain1.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapchain1.SampleDesc.Count = 1;

	Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;
	factory4->CreateSwapChainForHwnd(m_commandQueue.Get(), Window::GetHwnd(), &swapchain1, nullptr, nullptr, &swapChain);
	factory4->MakeWindowAssociation(Window::GetHwnd(), 0);
	swapChain.As(&m_swapChain);
	m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();

	{
		D3D12_DESCRIPTOR_HEAP_DESC rtvDescHeap = {};
		rtvDescHeap.NumDescriptors = FrameCount;
		rtvDescHeap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		rtvDescHeap.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		m_device->CreateDescriptorHeap(&rtvDescHeap, IID_PPV_ARGS(&m_rtvHeap));

		D3D12_DESCRIPTOR_HEAP_DESC srvDescHeap = {};
		srvDescHeap.NumDescriptors = 1;
		srvDescHeap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; // Тип купи
		srvDescHeap.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE; // Прапор видимості для шейдерів
		m_device->CreateDescriptorHeap(&srvDescHeap, IID_PPV_ARGS(&m_srvHeap));

		D3D12_DESCRIPTOR_HEAP_DESC dsvDesc = {};
		dsvDesc.NumDescriptors = 1;
		dsvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		dsvDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		m_device->CreateDescriptorHeap(&dsvDesc, IID_PPV_ARGS(&m_dsvHeap));
		m_rtvDescriptorHeapSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
		m_srvDescriptorHeapSize = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		
	}
	{
		CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart());

		for (UINT frame = 0; frame < FrameCount; frame++)
		{
			m_swapChain->GetBuffer(frame, IID_PPV_ARGS(&m_renderBuffers[frame]));
			m_device->CreateRenderTargetView(m_renderBuffers[frame].Get(), nullptr, rtvHandle);
			rtvHandle.Offset(1, m_rtvDescriptorHeapSize);
		}
	}

	m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocator));
}

void Game2::LoadAssets()
{
	{
		D3D12_FEATURE_DATA_ROOT_SIGNATURE featureSignature;

		featureSignature.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_1;
		if (FAILED(m_device->CheckFeatureSupport(D3D12_FEATURE_ROOT_SIGNATURE, &featureSignature, sizeof(featureSignature))))
		{
			featureSignature.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_0;
		}

		CD3DX12_DESCRIPTOR_RANGE1 range[1];
		range[0].Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC);

		CD3DX12_ROOT_PARAMETER1 rootPArameters[2];
		rootPArameters[0].InitAsDescriptorTable(1,&range[0], D3D12_SHADER_VISIBILITY_PIXEL);
		rootPArameters[1].InitAsConstants(2, 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);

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


		CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC rootSignatureDescriptor;
		rootSignatureDescriptor.Init_1_1(_countof(rootPArameters), rootPArameters, 1, &sampler, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

		Microsoft::WRL::ComPtr<ID3DBlob> signature;
		Microsoft::WRL::ComPtr<ID3DBlob> error;

		D3D12SerializeVersionedRootSignature(&rootSignatureDescriptor, &signature, &error);

		m_device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_rootSignature));
	}
	{
#if defined(_DEBUG)
		UINT compileFlag = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
		UINT compileFlag = 0
#endif

		Microsoft::WRL::ComPtr<ID3DBlob> vertexShader;
		Microsoft::WRL::ComPtr<ID3DBlob> pixelShader;
		Microsoft::WRL::ComPtr<ID3DBlob> glowpixelShader;

		Microsoft::WRL::ComPtr<ID3DBlob> errors;

		HRESULT hr;

		hr = D3DCompileFromFile(
			GetAssettsFullPath(L"shader.hlsl").c_str(),
			nullptr,
			nullptr,
			"PSMain",
			"ps_5_0",
			compileFlag,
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
			compileFlag,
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
		errors.Reset();
		hr = D3DCompileFromFile(
			GetAssettsFullPath(L"shader.hlsl").c_str(),
			nullptr,
			nullptr,
			"PSGlow",
			"ps_5_0",
			compileFlag,
			0,
			&glowpixelShader,
			&errors
		);

		if (FAILED(hr))
		{
			if (errors)
				OutputDebugStringA((char*)errors->GetBufferPointer());

			throw std::runtime_error("Pixel GFlow Shader compilation failed");
		}


		D3D12_INPUT_ELEMENT_DESC inputElements[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 20, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			
		};

		D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDescriptor = {};

		psoDescriptor.InputLayout = { inputElements,_countof(inputElements)};
		psoDescriptor.pRootSignature = m_rootSignature.Get();
		psoDescriptor.VS = CD3DX12_SHADER_BYTECODE(vertexShader.Get());
		psoDescriptor.PS = CD3DX12_SHADER_BYTECODE(pixelShader.Get());
		psoDescriptor.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
		psoDescriptor.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
		// включить проверку глубины
		psoDescriptor.DepthStencilState.DepthEnable = TRUE;
		// нарисованный пиксель запоминает свою глубину
		psoDescriptor.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
		// рисовать, если пиксель ближе или на том же расстоянии
		psoDescriptor.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
		// формат должен совпадать с буфером
		psoDescriptor.DSVFormat = DXGI_FORMAT_D32_FLOAT;
		psoDescriptor.DepthStencilState.StencilEnable = FALSE;
		psoDescriptor.SampleMask = UINT_MAX;
		psoDescriptor.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		psoDescriptor.NumRenderTargets = 1;
		psoDescriptor.RTVFormats[0] = DXGI_FORMAT_B8G8R8A8_UNORM;
		psoDescriptor.SampleDesc.Count = 1;
		m_device->CreateGraphicsPipelineState(&psoDescriptor, IID_PPV_ARGS(&m_pipelineState));

		D3D12_RENDER_TARGET_BLEND_DESC glowBlend = {};
		glowBlend.BlendEnable = TRUE;
		glowBlend.LogicOpEnable = FALSE;
		glowBlend.SrcBlend = D3D12_BLEND_SRC_ALPHA;
		glowBlend.DestBlend = D3D12_BLEND_ONE;
		glowBlend.BlendOp = D3D12_BLEND_OP_ADD;
		glowBlend.SrcBlendAlpha = D3D12_BLEND_ONE; //* 1
		glowBlend.DestBlendAlpha = D3D12_BLEND_ZERO; //Cущуствующие изобравдение на 0;
		glowBlend.BlendOpAlpha = D3D12_BLEND_OP_ADD;//cложение
		glowBlend.LogicOp = D3D12_LOGIC_OP_NOOP;
		glowBlend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

		psoDescriptor.BlendState.RenderTarget[0] = glowBlend;
		psoDescriptor.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		psoDescriptor.PS = CD3DX12_SHADER_BYTECODE(glowpixelShader.Get());
		m_device->CreateGraphicsPipelineState(&psoDescriptor, IID_PPV_ARGS(&m_pipelineStateGlow));
	}
	m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,m_commandAllocator.Get(), m_pipelineState.Get(), IID_PPV_ARGS(&m_commandList));
	
	{


		std::vector<Vertex> vertices;
		std::vector<UINT16> indices;
		auto addTriangle = [&](float cx, float cy, float size)
			{
				
				UINT firstIndex = (UINT)indices.size();
				UINT  baseVertex = (UINT)vertices.size();
				indices.insert(indices.end(), { 0,1,2 });
				vertices.push_back({ {0.0f,  size * aspectRatio, 0.0f},{0.5f, 0.0f}});
				vertices.push_back({ { size, -size * aspectRatio, 0.0f}, {1.0f, 1.0f} });
				vertices.push_back({ {-size, -size * aspectRatio, 0.0f}, {0.0f, 1.0f} });
				m_shapes.push_back({ firstIndex, (UINT)indices.size() - firstIndex,baseVertex, cx, cy, });
			};

		auto addRect = [&](float cx, float cy, float w, float h)
			{
				
				UINT firstIndex = (UINT)indices.size();
				UINT  baseVertex = (UINT)vertices.size();
				indices.insert(indices.end(), { 0,1,2, 0,2,3 });
				float x0 = -w / 2, x1 = w / 2;
				float y0 = (-h / 2) * aspectRatio, y1 = (h / 2) * aspectRatio;

				vertices.push_back({ {x0, y1, 0.0f}, {0.0f, 0.0f} });
				vertices.push_back({ {x1, y1, 0.0f}, {1.0f, 0.0f} });
				vertices.push_back({ {x1, y0, 0.0f}, {1.0f, 1.0f} });
				vertices.push_back({ {x0, y0, 0.0f}, {0.0f, 1.0f} });
				m_shapes.push_back({ firstIndex, (UINT)indices.size() - firstIndex,baseVertex, cx, cy, });
			};

			auto addCircle = [&](float cx, float cy, float r)
				{

					UINT firstIndex = (UINT)indices.size();
					UINT  baseVertex = (UINT)vertices.size();
					const int segments = 32;
					const float pi = 3.14159265f;

					vertices.push_back({ {0.0f, 0.0f, 0.0f}, {0.5f, 0.5f} });
					for (int i = 0; i < segments; ++i)
					{
						float a0 = 2.0f * pi * i / segments;
						vertices.push_back({ {r * cosf(a0), r * sinf(a0) * aspectRatio, 0.0f},
											 {0.5f + 0.5f * cosf(a0), 0.5f - 0.5f * sinf(a0)} });
						indices.push_back(0);// Центр
						indices.push_back((UINT16)(1 + (i + 1) % segments)); //Следущая точка
						indices.push_back((UINT16)(1 + i));//Текущая точка
					}
					m_shapes.push_back({ firstIndex, (UINT)indices.size() - firstIndex,baseVertex, cx, cy });
				};

			auto addStar = [&](float cx, float cy, float r)
				{

					UINT firstIndex = (UINT)indices.size();
					UINT  baseVertex = (UINT)vertices.size();
					const int segments = 10;
					const float pi = 3.14159265f;

					vertices.push_back({ {0.0f, 0.0f, 0.0f}, {0.5f, 0.5f} });
					for (int i = 0; i < segments; ++i)
					{
						float a0 = 2.0f * pi * i / segments;
						float radius = (i % 2 == 0) ? r : r * 0.4f;   // новая строка
						float k = radius / r;                         // новая строка, для UV
						vertices.push_back({ {radius * cosf(a0), radius * sinf(a0) * aspectRatio, 0.0f},
						 {0.5f + 0.5f * k * cosf(a0), 0.5f - 0.5f * k * sinf(a0)} });
						indices.push_back(0);// Центр
						indices.push_back((UINT16)(1 + (i + 1) % segments)); //Следущая точка
						indices.push_back((UINT16)(1 + i));//Текущая точка
					}
					m_shapes.push_back({ firstIndex, (UINT)indices.size() - firstIndex,baseVertex, cx, cy });
				};

			addTriangle(-0.6f, 0.0f, 0.2f);
			addRect(0.0f, 0.0f, 0.3f, 0.3f);
			addCircle(0.6f, 0.0f, 0.2f);
			addStar(0.0f, 0.6f, 0.1f);
			for (auto& v : vertices) v.position.z = 0.5;

			m_VertexCount = (UINT)vertices.size();
			m_indexCount = (UINT)indices.size();

			const UINT vertexBufferSize = m_VertexCount * sizeof(Vertex);
			const UINT indexBufferSize = m_indexCount * sizeof(UINT16);

			D3D12_HEAP_PROPERTIES heapProps = {};
			heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

			CD3DX12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(vertexBufferSize);
			CD3DX12_RESOURCE_DESC indexresourceDesc = CD3DX12_RESOURCE_DESC::Buffer(indexBufferSize);

			m_device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_vertexBuffer));
			m_device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &indexresourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_indexBuffer));

			void* pVertexDataBegin;
			CD3DX12_RANGE readRange(0, 0);
			m_vertexBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pVertexDataBegin));
			memcpy(pVertexDataBegin, vertices.data(), vertexBufferSize);
			m_vertexBuffer->Unmap(0, nullptr);



			void* pIndexDataBegin;
			m_indexBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pIndexDataBegin));
			memcpy(pIndexDataBegin, indices.data(), indexBufferSize);
			m_indexBuffer->Unmap(0, nullptr);


			m_verteBufferView.BufferLocation = m_vertexBuffer->GetGPUVirtualAddress();
			m_verteBufferView.SizeInBytes = vertexBufferSize;
			m_verteBufferView.StrideInBytes = sizeof(Vertex);

			m_indexBufferView.BufferLocation = m_indexBuffer->GetGPUVirtualAddress();
			m_indexBufferView.SizeInBytes = indexBufferSize;
			m_indexBufferView.Format = DXGI_FORMAT_R16_UINT;

	}
	{
		// буфер будет в видеопамяти
		CD3DX12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE_DEFAULT);
		// 2D-ресурс размером с окно, одно float на пиксель
		// 1,1,1,0: один слой, один mip, один сэмпл, качество 0
		auto desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, GetWidth(), GetHeight(),
			1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
		// каким значением обычно очищаем: 1.0, самое дальнее
		CD3DX12_CLEAR_VALUE clear(DXGI_FORMAT_D32_FLOAT, 1.0f, 0);
		// создаём буфер сразу в состоянии «пишем глубину»
		m_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
			D3D12_RESOURCE_STATE_DEPTH_WRITE, &clear, IID_PPV_ARGS(&m_depthBuffer));
		// кладём его дескриптор в кучу
		m_device->CreateDepthStencilView(m_depthBuffer.Get(), nullptr,
			m_dsvHeap->GetCPUDescriptorHandleForHeapStart());
	}
	{
		const UINT ParticleBufferSize = MaxParticles * 6 * sizeof(Vertex);

		CD3DX12_HEAP_PROPERTIES uploadHeap = {};
		uploadHeap.Type = D3D12_HEAP_TYPE_UPLOAD;

		CD3DX12_RESOURCE_DESC heapSize = CD3DX12_RESOURCE_DESC::Buffer(ParticleBufferSize);

		m_device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &heapSize, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_particleBuffer));

		CD3DX12_RANGE readRange(0, 0);

		m_particleBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pParticleDataBegin));

		m_particleBufferView.BufferLocation = m_particleBuffer->GetGPUVirtualAddress();
		m_particleBufferView.SizeInBytes = ParticleBufferSize;
		m_particleBufferView.StrideInBytes = sizeof(Vertex);
	}
	Microsoft::WRL::ComPtr<ID3D12Resource2> textureUploadKeep;
	{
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

		CD3DX12_HEAP_PROPERTIES defProp = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);

		m_device->CreateCommittedResource(&defProp, D3D12_HEAP_FLAG_NONE, &textureDescriptor, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_texture));

		CD3DX12_HEAP_PROPERTIES uploadProp = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);

		const UINT uploadKeepSize = GetRequiredIntermediateSize(m_texture.Get(), 0, 1);
		CD3DX12_RESOURCE_DESC bufferDest = CD3DX12_RESOURCE_DESC::Buffer(uploadKeepSize);

		m_device->CreateCommittedResource(&uploadProp, D3D12_HEAP_FLAG_NONE, &bufferDest, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&textureUploadKeep));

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

		UpdateSubresources(m_commandList.Get(), m_texture.Get(), textureUploadKeep.Get(), 0, 0, 1, &textureData);

		CD3DX12_RESOURCE_BARRIER transition = CD3DX12_RESOURCE_BARRIER::Transition(m_texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		m_commandList->ResourceBarrier(1, &transition);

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

		m_device->CreateShaderResourceView(m_texture.Get(), &srvDescriptor, m_srvHeap->GetCPUDescriptorHandleForHeapStart());
	}
	 m_commandList->Close();
	 ID3D12CommandList* ppCommandList[] = { m_commandList.Get() };;
	 m_commandQueue->ExecuteCommandLists(_countof(ppCommandList), ppCommandList);

	{
		m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence));
		m_fenceValue = 1;

		m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		
		if (m_fenceEvent == nullptr)
		{
			throw std::runtime_error("CreateEvent failed");
		}
		WaitForPreviusFrame();

	}

}

void Game2::PopulateCommandList()
{
	m_commandAllocator->Reset();
	m_commandList->Reset(m_commandAllocator.Get(), m_pipelineState.Get());
	m_commandList->SetGraphicsRootSignature(m_rootSignature.Get());
	ID3D12DescriptorHeap* ppHeaps[] = { m_srvHeap.Get() };
	m_commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);
	m_commandList->SetGraphicsRootDescriptorTable(0, m_srvHeap->GetGPUDescriptorHandleForHeapStart());
	m_commandList->RSSetViewports(1, &m_vievPort);
	m_commandList->RSSetScissorRects(1, &m_scesorRect);


	CD3DX12_RESOURCE_BARRIER transitionBarrier =
		CD3DX12_RESOURCE_BARRIER::Transition(m_renderBuffers[m_frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);

	m_commandList->ResourceBarrier(1, &transitionBarrier);

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart(), m_frameIndex, m_rtvDescriptorHeapSize);
	auto dsv = m_dsvHeap->GetCPUDescriptorHandleForHeapStart();
	m_commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsv);   // вместо старой строки
	m_commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	const float bgClearColor[] = { 0.1f,0.1f,0.1f,0.1f };
	m_commandList->ClearRenderTargetView(rtvHandle, bgClearColor, 0, nullptr);

	m_commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	m_commandList->IASetVertexBuffers(0, 1, &m_verteBufferView);
	m_commandList->IASetIndexBuffer(&m_indexBufferView);
	for (const auto& s : m_shapes)
	{
		m_commandList->SetGraphicsRoot32BitConstants(1, 2, &s.cx,0);
		m_commandList->DrawIndexedInstanced(s.IndexCount, 1, s.firstIndex, s.baseVertex, 0);
	}
	if (m_particleVertexCount > 0)
	{
		m_commandList->SetPipelineState(m_pipelineStateGlow.Get());
		float zero[2] = { 0.0f,0.0f };
		m_commandList->SetGraphicsRoot32BitConstants(1, 2, zero, 0);
		m_commandList->IASetVertexBuffers(0, 1, &m_particleBufferView);
		m_commandList->DrawInstanced(m_particleVertexCount, 1, 0, 0);
	}
	
	transitionBarrier = CD3DX12_RESOURCE_BARRIER::Transition(m_renderBuffers[m_frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,  D3D12_RESOURCE_STATE_PRESENT);

	m_commandList->ResourceBarrier(1, &transitionBarrier);
	m_commandList->Close();

}

void Game2::WaitForPreviusFrame()
{
	const UINT fence = m_fenceValue;
	m_commandQueue->Signal(m_fence.Get(), fence);
	++m_fenceValue;

	if (m_fence->GetCompletedValue() < fence)
	{
		m_fence->SetEventOnCompletion(fence, m_fenceEvent);
		WaitForSingleObject(m_fenceEvent, INFINITE);
	}
	
	m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
}







