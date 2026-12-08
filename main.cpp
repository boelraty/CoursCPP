#include <itkBinaryThresholdImageFilter.h>
#include <itkConnectedComponentImageFilter.h>
#include <itkGDCMImageIO.h>
#include <itkGDCMSeriesFileNames.h>
#include <itkImage.h>
#include <itkImageSeriesReader.h>
#include <itkRelabelComponentImageFilter.h>

#include <vtkActor.h>
#include <vtkDecimatePro.h>
#include <vtkImageData.h>
#include <vtkMarchingCubes.h>
#include <vtkNew.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSTLWriter.h>
#include <vtkSmoothPolyDataFilter.h>

#include <algorithm>
#include <iostream>
#include <limits>

int main()
{
	// 1. Lire la premiere serie DICOM.
	const char* directory = "/home/vsimoes/Data/ShoulderCases/Patient521/DICOM/Raw2";
	auto filenames = itk::GDCMSeriesFileNames::New();
	filenames->SetDirectory(directory);

	using Volume = itk::Image<short, 3>;
	auto reader = itk::ImageSeriesReader<Volume>::New();
	reader->SetImageIO(itk::GDCMImageIO::New());
	reader->SetFileNames(filenames->GetFileNames(filenames->GetSeriesUIDs().at(0)));
	reader->Update();

	// 2. Seuiller l'os et conserver les grandes regions connexes.
	using Mask = itk::Image<unsigned char, 3>;
	const short boneThreshold = 300;
	auto threshold = itk::BinaryThresholdImageFilter<Volume, Mask>::New();
	threshold->SetInput(reader->GetOutput());
	threshold->SetLowerThreshold(boneThreshold);
	threshold->SetUpperThreshold(std::numeric_limits<short>::max());
	threshold->SetInsideValue(1);
	threshold->SetOutsideValue(0);

	using Labels = itk::Image<unsigned int, 3>;
	auto components = itk::ConnectedComponentImageFilter<Mask, Labels>::New();
	components->SetInput(threshold->GetOutput());

	const unsigned long minimumRegionSize = 1000000;
	auto largeRegions = itk::RelabelComponentImageFilter<Labels, Labels>::New();
	largeRegions->SetInput(components->GetOutput());
	largeRegions->SetMinimumObjectSize(minimumRegionSize);
	largeRegions->Update();
	std::cout << "Regions : " << largeRegions->GetNumberOfObjects() << '\n';

	// 3. Copier le masque dans VTK, sans appliquer la direction DICOM.
	auto* volume = largeRegions->GetOutput();
	const auto size = volume->GetLargestPossibleRegion().GetSize();
	const auto spacing = volume->GetSpacing();
	const auto origin = volume->GetOrigin();
	const int nx = static_cast<int>(size[0]);
	const int ny = static_cast<int>(size[1]);
	const int nz = static_cast<int>(size[2]);

	// Une bordure de zeros permet de fermer la surface aux limites du volume.
	vtkNew<vtkImageData> vtkVolume;
	vtkVolume->SetExtent(-1, nx, -1, ny, -1, nz);
	vtkVolume->SetSpacing(spacing[0], spacing[1], spacing[2]);
	vtkVolume->SetOrigin(origin[0], origin[1], origin[2]);
	vtkVolume->AllocateScalars(VTK_UNSIGNED_CHAR, 1);
	auto* buffer = static_cast<unsigned char*>(vtkVolume->GetScalarPointer(-1, -1, -1));
	std::fill_n(buffer, vtkVolume->GetNumberOfPoints(), 0);

	const auto* pixels = volume->GetBufferPointer();
	for (int z = 0; z < nz; ++z)
	{
		for (int y = 0; y < ny; ++y)
		{
			auto* row = static_cast<unsigned char*>(vtkVolume->GetScalarPointer(0, y, z));
			for (int x = 0; x < nx; ++x)
			{
				row[x] = *pixels++ != 0;
			}
		}
	}

	// 4. Extraire l'interface entre le fond (0) et l'os (1).
	vtkNew<vtkMarchingCubes> surface;
	surface->SetInputData(vtkVolume);
	surface->SetValue(0, 0.5);
	surface->Update();
	
	auto* mesh = surface->GetOutput();
	std::cout << "Points : " << mesh->GetNumberOfPoints()
	          << "\nTriangles : " << mesh->GetNumberOfPolys() << std::endl;

	// 5. Reduire de 50 % les triangles, puis lisser en 10 iterations.
	vtkNew<vtkDecimatePro> decimate;
	decimate->SetInputConnection(surface->GetOutputPort());
	decimate->SetTargetReduction(0.8);
	decimate->Update();

	// vtkNew<vtkSmoothPolyDataFilter> smooth;
	// smooth->SetInputConnection(decimate->GetOutputPort());
	// smooth->SetNumberOfIterations(10);
	// smooth->Update();

	// 6. Analyser, exporter et afficher le maillage final.
	auto* mesh2 = decimate->GetOutput();
	std::cout << "Points : " << mesh2->GetNumberOfPoints()
	          << "\nTriangles : " << mesh2->GetNumberOfPolys() << std::endl;

	const char* outputFilename = "Shoulder.stl";
	vtkNew<vtkSTLWriter> writer;
	writer->SetFileName(outputFilename);
	writer->SetFileTypeToBinary();
	writer->SetInputConnection(decimate->GetOutputPort());
	writer->Write();

	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputConnection(decimate->GetOutputPort());
	mapper->ScalarVisibilityOff();
	vtkNew<vtkActor> actor;
	actor->SetMapper(mapper);
	vtkNew<vtkRenderer> renderer;
	renderer->AddActor(actor);
	renderer->SetBackground(0.1, 0.1, 0.2);
	renderer->ResetCamera();
	vtkNew<vtkRenderWindow> window;
	window->AddRenderer(renderer);
	window->SetSize(800, 600);
	vtkNew<vtkRenderWindowInteractor> interactor;
	interactor->SetRenderWindow(window);
	window->Render();
	interactor->Start();
	return 0;
}
