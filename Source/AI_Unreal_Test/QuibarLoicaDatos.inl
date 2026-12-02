// Generado por SourceArt/glb2loica.py: rig de la loica en reposo (metros y radianes del espacio glTF; Y arriba, +Z al frente).
struct FLoicaPieza { const TCHAR* Nombre; const TCHAR* Padre; float Pos[3]; float Rot[3]; float Escala; };
static const FLoicaPieza GLoicaPiezas[] = {
	{ TEXT("Cuerpo"), nullptr, { 0.0000f, 0.0000f, 0.0000f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("Cabeza"), TEXT("Cuerpo"), { 0.0000f, 0.2800f, 0.0800f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("OjoI"), TEXT("Cabeza"), { 0.1600f, 0.1200f, 0.1400f }, { -0.0000f, 0.0000f, -0.0000f }, 1.00f },
	{ TEXT("OjoD"), TEXT("Cabeza"), { -0.1600f, 0.1200f, 0.1400f }, { -0.0000f, 0.0000f, -0.0000f }, 1.00f },
	{ TEXT("LagrimaI"), TEXT("Cabeza"), { 0.1720f, 0.0350f, 0.1550f }, { -0.0000f, 0.5000f, -0.0000f }, 1.00f },
	{ TEXT("LagrimaD"), TEXT("Cabeza"), { -0.1720f, 0.0350f, 0.1550f }, { -0.0000f, -0.5000f, -0.0000f }, 1.00f },
	{ TEXT("PicoInf"), TEXT("Cabeza"), { 0.0000f, 0.0700f, 0.2000f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("AlaI"), TEXT("Cuerpo"), { 0.2500f, 0.0800f, 0.0400f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("PuntaAlaI"), TEXT("AlaI"), { 0.0800f, -0.2800f, 0.0400f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("PulgarI"), TEXT("PuntaAlaI"), { 0.0000f, 0.0200f, 0.1100f }, { 1.3195f, 0.0000f, 0.0000f }, 0.60f },
	{ TEXT("AlaD"), TEXT("Cuerpo"), { -0.2500f, 0.0800f, 0.0400f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("PuntaAlaD"), TEXT("AlaD"), { -0.0800f, -0.2800f, 0.0400f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("PulgarD"), TEXT("PuntaAlaD"), { 0.0000f, 0.0200f, 0.1100f }, { 1.3195f, 0.0000f, 0.0000f }, 0.60f },
	{ TEXT("Cola"), TEXT("Cuerpo"), { 0.0000f, -0.1200f, -0.2800f }, { 0.2500f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("PataI"), TEXT("Cuerpo"), { 0.1100f, -0.2600f, 0.0200f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
	{ TEXT("PataD"), TEXT("Cuerpo"), { -0.1100f, -0.2600f, 0.0200f }, { 0.0000f, 0.0000f, 0.0000f }, 1.00f },
};
