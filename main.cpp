#include <vtkActor.h>
#include <vtkBooleanOperationPolyDataFilter.h>
#include <vtkCleanPolyData.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSphereSource.h>

int main()
{
	// 1. Deux spheres de rayon 27 mm, avec des centres distants de 25 mm.
	vtkNew<vtkSphereSource> sphereA;
	sphereA->SetCenter(0, 0, 0);
	sphereA->SetRadius(27);
	sphereA->SetThetaResolution(48);
	sphereA->SetPhiResolution(48);

	vtkNew<vtkSphereSource> sphereB;
	sphereB->SetCenter(25, 0, 0);
	sphereB->SetRadius(27);
	sphereB->SetThetaResolution(48);
	sphereB->SetPhiResolution(48);

	// Fusionner les points avant les operations booleennes.
	vtkNew<vtkCleanPolyData> cleanA;
	cleanA->SetInputConnection(sphereA->GetOutputPort());

	vtkNew<vtkCleanPolyData> cleanB;
	cleanB->SetInputConnection(sphereB->GetOutputPort());

	// 2. Choisir une seule operation : commenter/decommenter les lignes.
	vtkNew<vtkBooleanOperationPolyDataFilter> operation;
	operation->SetInputConnection(0, cleanA->GetOutputPort());
	operation->SetInputConnection(1, cleanB->GetOutputPort());
	operation->SetOperationToDifference(); // A - B
	// operation->SetOperationToUnion();
	// operation->SetOperationToIntersection();

	// 3. Mapper et acteur du resultat.
	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputConnection(operation->GetOutputPort());
	mapper->ScalarVisibilityOff();
	vtkNew<vtkActor> actor;
	actor->SetMapper(mapper);
	actor->GetProperty()->SetColor(0.94, 0.90, 0.78);
	actor->GetProperty()->SetOpacity(1.0);

	// 4. Afficher le resultat dans une seule vue.
	vtkNew<vtkRenderer> renderer;
	renderer->SetBackground(0.1, 0.1, 0.2);
	renderer->AddActor(actor);
	renderer->ResetCamera();
	vtkNew<vtkRenderWindow> window;
	window->AddRenderer(renderer);
	window->SetWindowName("Operation booleenne");
	window->SetSize(800, 600);

	vtkNew<vtkRenderWindowInteractor> interactor;
	interactor->SetRenderWindow(window);
	vtkNew<vtkInteractorStyleTrackballCamera> style;
	interactor->SetInteractorStyle(style);
	window->Render();
	interactor->Start();
	return 0;
}
