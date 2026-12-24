namespace GreenCake;

public class PhysicsMaterial : Object
{
    internal PhysicsMaterial(int instanceID, int generation = 1) : base(instanceID, generation) { }

    static PhysicsMaterial()
    {
        Object.RegisterType<PhysicsMaterial>("PhysicsMaterial", (id, gen) => new PhysicsMaterial(id, gen));
    }

    public static PhysicsMaterial? Load(string path)
    {
        return Resources.Load<PhysicsMaterial>(path);
    }
}
