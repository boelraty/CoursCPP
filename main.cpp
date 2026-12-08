#include <vtkActor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSTLReader.h>

int main()
{
	// 1. Sources : lire les deux maillages STL.
	vtkNew<vtkSTLReader> scapulaSource;
	scapulaSource->SetFileName("/home/vsimoes/Downloads/scapula.stl");

	vtkNew<vtkSTLReader> humerusSource;
	humerusSource->SetFileName("/home/vsimoes/Downloads/humerus.stl");

	// 2. Mappers : connecter chaque source au pipeline de rendu.
	vtkNew<vtkPolyDataMapper> scapulaMapper;
	scapulaMapper->SetInputConnection(scapulaSource->GetOutputPort());
	scapulaMapper->ScalarVisibilityOff();

	vtkNew<vtkPolyDataMapper> humerusMapper;
	humerusMapper->SetInputConnection(humerusSource->GetOutputPort());
	humerusMapper->ScalarVisibilityOff();

	// 3. Acteurs : couleur ivoire proche de l'os et opacite (1 = opaque).
	double boneColor[3] = {0.94, 0.90, 0.78};
	double opacity = 1.0;

	vtkNew<vtkActor> scapulaActor;
	scapulaActor->SetMapper(scapulaMapper);
	scapulaActor->GetProperty()->SetColor(1, 0, 0);
	scapulaActor->GetProperty()->SetOpacity(opacity);

	vtkNew<vtkActor> humerusActor;
	humerusActor->SetMapper(humerusMapper);
	humerusActor->GetProperty()->SetColor(boneColor);
	humerusActor->GetProperty()->SetOpacity(opacity);

	// 4. Renderer : reunir les acteurs dans une scene et cadrer les deux os.
	vtkNew<vtkRenderer> renderer;
	renderer->AddActor(scapulaActor);
	renderer->AddActor(humerusActor);
	renderer->SetBackground(0.1, 0.1, 0.2);
	renderer->ResetCamera();

	// 5. RenderWindow : afficher la scene dans une fenetre.
	vtkNew<vtkRenderWindow> window;
	window->AddRenderer(renderer);
	window->SetWindowName("Scapula et humerus");
	window->SetSize(1000, 800);

	// 6. Interactor : manipuler la camera avec la souris.
	vtkNew<vtkRenderWindowInteractor> interactor;
	interactor->SetRenderWindow(window);
	vtkNew<vtkInteractorStyleTrackballCamera> style;
	interactor->SetInteractorStyle(style);

	window->Render();
	interactor->Start();
	return 0;
}
