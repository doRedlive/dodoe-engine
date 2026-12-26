namespace GreenCake;

public class ParticleEffect : Object
{
    internal ParticleEffect(int instanceID, int generation = 1) : base(instanceID, generation) { }

    static ParticleEffect()
    {
        Object.RegisterType<ParticleEffect>("ParticleEffect", (id, gen) => new ParticleEffect(id, gen));
    }

    public static ParticleEffect? Load(string path)
    {
        return Resources.Load<ParticleEffect>(path);
    }
}
