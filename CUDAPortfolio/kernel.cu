#include <cuda_runtime.h>
#include<device_launch_parameters.h>

#include<iostream>
#include<ctime>
#include<fstream>
#include<curand_kernel.h>

#include"Vector3.h"
#include"Ray.h"
#include"Hittable.h"
#include"HittableList.h"
#include"Sphere.h"
#include"Material.h"
#include"Metal.h"
#include "Dielectric.h"
#include"Camera.h"



#define checkCudaErrors(val) checkCuda((val), #val, __FILE__,__LINE__)

void checkCuda(cudaError_t result, char const* const func, const char* const file, int const line)
{
	if (result)
	{
		std::cerr << "CUDA error = " << static_cast<unsigned int> (result) << " at " << file << " : " << line << " '" << func << "\n";
		cudaDeviceReset();
		exit(99);
	}
}


//난반사 렌더링 - 재귀대신 LOOP

__device__ Color RayColor(const Ray& r, Hittable** world, curandState* randstate)
{

	Ray currentRay = r;

	Color currentAttenuation (1.0,1.0,1.0);

	for (int i = 0; i < 50; i++)
	{
		HitRecord rec;
		if ((*world)->Hit(currentRay, 0.01, DBL_MAX, rec))
		{
			Ray scattered;
			Color attenuation;
			if (rec.MaterialPtr->Scatter(currentRay, rec, attenuation, scattered, randstate))
			{
				currentAttenuation = currentAttenuation * attenuation;
				currentRay = scattered;
			}
			else
			{
				return Color(0.0, 0.0, 0.0);
			}
		}
		else
		{
			Vector3 unitDirection = UnitVector(currentRay.Direction());
			double t = 0.5 * (unitDirection.Y() + 1.0);
			Color c =  (1.0 - t)* Color(1.0, 1.0, 1.0) + t * Color(0.5, 0.7, 1.0);

			return currentAttenuation * c;
		}
	}

	return Color(0.0, 0.0, 0.0);
	
}

//각 픽셀마다 cuRand 난수 생성기를 초기화하는 커널
__global__ void renderInit(int maxX, int maxY, curandState* randState)
{
	int i = threadIdx.x + blockIdx.x * blockDim.x;
	int j = threadIdx.y + blockIdx.y * blockDim.y;

	if ((i >= maxX) || (j >= maxY))return;

	int pixelIndex = j * maxX + i;
	curand_init(1984, pixelIndex, 0, &randState[pixelIndex]);
}


//안티앨리어싱 
//각 픽셀에 numSamples만큼 랜덤 오프셋 적용
//재질 기반 산란 
__global__ void render(Vector3* framebuffer, int maxX, int maxY,
	int numSamples, Camera** camera,
	Hittable** world, curandState* randState)
{
	int i = threadIdx.x + blockIdx.x * blockDim.x;
	int j = threadIdx.y + blockIdx.y * blockDim.y;

	if ((i >= maxX) || (j >= maxY))return;

	int pixelIndex = j * maxX + i;

	curandState localRandState = randState[pixelIndex];
	Color col(0.0, 0.0, 0.0);

	for (int s = 0; s < numSamples; s++)
	{
		double u = double(i + curand_uniform(&localRandState)) / double(maxX);
		double v = double(j + curand_uniform(&localRandState)) / double(maxY);
		Ray r = (*camera)->GetRay(u, v,&localRandState);
		col += RayColor(r, world, &localRandState);
	}
	
	//난수 상태를 글로벌 메모리에 저장
	randState[pixelIndex] = localRandState;
	col = col / double(numSamples);

	//감마 보정 어두운 영역을 밝게 보정
	col[0] = sqrt(col[0]);
	col[1] = sqrt(col[1]);
	col[2] = sqrt(col[2]);

	framebuffer[pixelIndex] = col;

}

__global__ void createWorld(Hittable** list, Hittable** world, Camera** camera, int imageWidth, int imageHeight)
{
	if (threadIdx.x == 0 && blockIdx.x == 0)
	{
		//바닥 Lambertian
		list[0] = new Sphere(
			Vector3(0.0, -100.5, -1.0), 100.0,
			new Lambertian(Color(0.8, 0.8, 0.0))
		);

		//중앙 난반사 구체
		list[1] = new Sphere(
			Vector3(0.0, 0.0, -1.0), 0.5,
			new Lambertian(Color(0.1, 0.2, 0.5))
		);

		//오른쪽 : 금속 구체
		list[2] = new Sphere(
			Vector3(1.0, 0.0, -1.0), 0.5,
			new Metal(Color(0.8, 0.6, 0.2), 0.0));
		//왼쪽 : 유리 구체

		list[3] = new Sphere(
			Vector3(-1.0, 0.0, -1.0), 0.5,
			new Dielectric(1.5));

		//왼쪽 내부 
		list[4] = new Sphere(
			Vector3(-1.0, 0.0, -1.0), -0.45,
			new Dielectric(1.5));

		*world = new HittableList(list, 4);

		Vector3 lookfrom(3.0, 3.0, 2.0);
		Vector3 lookat(0.0, 0.0, -1.0);
		double distToFocus = (lookfrom - lookat).Length();
		double aperture = 2.0;

		//피사계 심도 카메라
		*camera = new Camera(
			lookfrom,
			lookat,
			Vector3(0.0,1.0,0.0),
			20.0,
			double(imageWidth)/double(imageHeight),
			aperture,
			distToFocus
		);
	}
}

__global__ void freeWorld(Hittable** list, Hittable** world, Camera** camera)
{
	if (threadIdx.x == 0 && blockIdx.x == 0)
	{
		delete list[0];
		delete list[1];
		delete list[2];
		delete list[3];
		delete list[4];

		delete *world;
		delete *camera;
	}
}

int main()
{
	int imageWidth = 1440;
	int imageHeight = 720;
	int numSamples = 100;

	int blockWidth = 8;
	int blockHeight = 8;

	checkCudaErrors(cudaDeviceSetLimit(cudaLimitStackSize, 8192));

	std::cerr << "Rendering a" << imageHeight << "x" << "imageHeight" << " image "
		<< "in " << blockWidth << "x" << blockHeight << " blocks. \n";

	int numPixels = imageWidth * imageHeight;

	size_t frameBufferSize = numPixels * sizeof(Vector3);

	//GPU에 프레임 버퍼 할당
	Vector3* frameBuffer;
	checkCudaErrors(cudaMallocManaged((void**)&frameBuffer, frameBufferSize));

	//Crand 상태 배열 할당
	curandState* randState;
	checkCudaErrors(cudaMalloc((void**)&randState, numPixels * sizeof(curandState)));


	//월드 오브젝트 Gpu에 할당
	Hittable** list;
	checkCudaErrors(cudaMalloc((void**)&list, 5 * sizeof(Hittable*)));
	Hittable** world;
	checkCudaErrors(cudaMalloc((void**)&world, sizeof(Hittable*)));
	Camera** camera;
	checkCudaErrors(cudaMalloc((void**)&camera, sizeof(Camera*)));

	createWorld << <1, 1 >> > (list, world, camera, imageWidth,imageHeight);
	checkCudaErrors(cudaGetLastError());
	checkCudaErrors(cudaDeviceSynchronize());


	clock_t start, stop;
	start = clock();

	dim3 blocks(imageWidth / blockWidth + 1, imageHeight / blockHeight + 1);
	dim3 threads(blockWidth, blockHeight);


	//1.Curand 초기화
	renderInit << <blocks, threads >> > (imageWidth, imageHeight, randState);
	checkCudaErrors(cudaGetLastError());
	checkCudaErrors(cudaDeviceSynchronize());

	//2 . 안티 앨리어싱 render
	render << <blocks, threads >> > (frameBuffer, imageWidth, imageHeight,
		numSamples,camera,world,randState);
	checkCudaErrors(cudaGetLastError());
	checkCudaErrors(cudaDeviceSynchronize());

	stop = clock();
	double timerSeconds = ((double)(stop - start)) / CLOCKS_PER_SEC;
	std::cerr << "took " << timerSeconds << " seconds.\n";

	std::ofstream outfile("output.ppm");
	outfile << "P3\n" << imageWidth << " " << imageHeight << "\n255\n";

	for (int j = imageHeight - 1; j >= 0; j--)
	{
		std::cerr << "\rWriting scanline " << (imageHeight - 1 - j) << " / " << imageHeight << std::flush;
		for (int i = 0; i < imageWidth; i++)
		{
			size_t pixelIndex = j * imageWidth + i;
			Color col = frameBuffer[pixelIndex];

			int ir = int(255.99 * col.X());
			int ig = int(255.99 * col.Y());
			int ib = int(255.99 * col.Z());

			outfile << ir << " " << ig << " " << ib << "\n";
		}

		
	}
	outfile.close();
	std::cerr << "\nDone. Saved to output.ppm\n";


	//GPU 메모리 해제
	freeWorld << <1, 1 >> > (list, world,camera);
	checkCudaErrors(cudaGetLastError());
	checkCudaErrors(cudaDeviceSynchronize());

	checkCudaErrors(cudaFree(randState));
	checkCudaErrors(cudaFree(list));
	checkCudaErrors(cudaFree(world));
	checkCudaErrors(cudaFree(camera));
	checkCudaErrors(cudaFree(frameBuffer));

	return 0;
}