#include <vtkActor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkLineSource.h>
#include <vtkMath.h>
#include <vtkNew.h>
#include <vtkPlaneSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkSTLReader.h>
#include <vtkSphereSource.h>

#include <iostream>

int main()
{
	// 1. Source : lire le maillage STL de la scapula.
	vtkNew<vtkSTLReader> scapulaSource;
	scapulaSource->SetFileName("/home/vsimoes/Downloads/OOEL009_data/scapula_077.stl");

	// 2. Mapper : connecter la source au pipeline de rendu.
	vtkNew<vtkPolyDataMapper> scapulaMapper;
	scapulaMapper->SetInputConnection(scapulaSource->GetOutputPort());
	scapulaMapper->ScalarVisibilityOff();

	// 3. Acteur : couleur ivoire proche de l'os et opacite (1 = opaque).
	double boneColor[3] = {0.94, 0.90, 0.78};
	double opacity = 1.0;

	vtkNew<vtkActor> scapulaActor;
	scapulaActor->SetMapper(scapulaMapper);
	scapulaActor->GetProperty()->SetColor(boneColor); //(1, 0, 0)
	scapulaActor->GetProperty()->SetOpacity(opacity);

	// 4. Renderer : ajouter la scapula a la scene.
	vtkNew<vtkRenderer> renderer;
	renderer->AddActor(scapulaActor);
	renderer->SetBackground(0.1, 0.1, 0.2);

	// Exercice 1 : sphere orange semi-transparente, dimensions en mm.
	vtkNew<vtkSphereSource> sphere;
	sphere->SetCenter(128, 62, 106);
	sphere->SetRadius(27);
	sphere->SetThetaResolution(48);
	sphere->SetPhiResolution(48);

	vtkNew<vtkPolyDataMapper> sphereMapper;
	sphereMapper->SetInputConnection(sphere->GetOutputPort());
	vtkNew<vtkActor> sphereActor;
	sphereActor->SetMapper(sphereMapper);
	sphereActor->GetProperty()->SetColor(1.0, 0.5, 0.0);
	sphereActor->GetProperty()->SetOpacity(0.5);
	renderer->AddActor(sphereActor);

	// Exercice 2 : axe transversal de 60 mm depuis le centre de la glene.
	double glene[3] = {107, 76, 108};
	double direction[3] = {0.74, -0.62, -0.25};
	vtkMath::Normalize(direction);
	double longueur = 60.0;
	double arrivee[3];
	for (int i = 0; i < 3; ++i)
	{
		arrivee[i] = glene[i] + longueur * direction[i];
	}

	vtkNew<vtkLineSource> axe;
	axe->SetPoint1(glene);
	axe->SetPoint2(arrivee);
	vtkNew<vtkPolyDataMapper> axeMapper;
	axeMapper->SetInputConnection(axe->GetOutputPort());
	vtkNew<vtkActor> axeActor;
	axeActor->SetMapper(axeMapper);
	axeActor->GetProperty()->SetColor(0.1, 0.4, 1.0);
	axeActor->GetProperty()->SetLineWidth(4);
	renderer->AddActor(axeActor);

	// Exercice 3 : plan de 80 x 80 mm, centre sur la glene comme sur l'enonce.
	double normale[3] = {-0.64, -0.77, 0.02};
	vtkNew<vtkPlaneSource> plan;
	plan->SetOrigin(-40, -40, 0);
	plan->SetPoint1(40, -40, 0);
	plan->SetPoint2(-40, 40, 0);
	plan->SetNormal(normale);
	plan->SetCenter(glene);

	vtkNew<vtkPolyDataMapper> planMapper;
	planMapper->SetInputConnection(plan->GetOutputPort());
	vtkNew<vtkActor> planActor;
	planActor->SetMapper(planMapper);
	planActor->GetProperty()->SetColor(0.2, 0.8, 0.4);
	planActor->GetProperty()->SetOpacity(0.4);
	renderer->AddActor(planActor);

	// Exercice 4 : repere local au plan, en supposant Z global superieur.
	vtkMath::Normalize(normale);
	double z[3] = {0, 0, 1};
	double transverse[3];
	vtkMath::Cross(z, normale, transverse);
	vtkMath::Normalize(transverse);
	double superieur[3];
	vtkMath::Cross(normale, transverse, superieur);
	vtkMath::Normalize(superieur);

	// Projeter l'axe dans les plans transverse/normale et transverse/superieur.
	double composanteTransverse = vtkMath::Dot(direction, transverse);
	double axeVersion[3] = {composanteTransverse, vtkMath::Dot(direction, normale), 0};
	double axeInclinaison[3] = {composanteTransverse, vtkMath::Dot(direction, superieur), 0};
	double reference[3] = {1, 0, 0};
	double version = vtkMath::DegreesFromRadians(
		vtkMath::AngleBetweenVectors(axeVersion, reference));
	double inclinaison = vtkMath::DegreesFromRadians(
		vtkMath::AngleBetweenVectors(axeInclinaison, reference));
	std::cout << "Repere scapulaire (Z global superieur) - angles non signes\n"
	          << "Version : " << version << " deg\n"
	          << "Inclinaison : " << inclinaison << " deg" << std::endl;

	renderer->ResetCamera();

	// 5. RenderWindow : afficher la scene dans une fenetre.
	vtkNew<vtkRenderWindow> window;
	window->AddRenderer(renderer);
	window->SetWindowName("Scapula");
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
