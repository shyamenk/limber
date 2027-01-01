#include "catalog.h"

double Routine::seconds() const {
    double total = 0;
    for (const Exercise &exercise : exercises)
        total += gap + exercise.seconds();
    return total;
}

QList<Routine> Catalog::routines() {
    const QString posturite = "Posturite, Workstation Exercises";
    const QString posturiteLink = "https://www.qmu.ac.uk/media/8d8921c66873812/workstation-exercises.pdf";
    const QString kaiser = "Kaiser Permanente, Wrist: Exercises";
    const QString kaiserLink =
        "https://healthy.kaiserpermanente.org/health-wellness/health-encyclopedia/he.Wrist-Exercises.ad1518";

    // Holds and repetitions stay within what each source says.
    const Exercise shoulderRolls{"shoulder-rolls",
                                 Exercise::Repeat,
                                 1.5,
                                 0,
                                 10,
                                 1,
                                 tr("Shoulder rolls"),
                                 tr("Roll your shoulders slowly up, back and down."),
                                 tr("Don't rush. Keep your arms loose."),
                                 tr("Feel it around your shoulders."),
                                 posturite,
                                 posturiteLink};
    const Exercise sideNeck{"side-neck",
                            Exercise::Hold,
                            2,
                            10,
                            3,
                            2,
                            tr("Side neck stretch"),
                            tr("Lower your ear slowly towards your shoulder."),
                            tr("Don't lift your shoulder to meet your ear."),
                            tr("Feel it along the other side of your neck."),
                            posturite,
                            posturiteLink};
    const Exercise chinTuck{"chin-tuck",
                            Exercise::Repeat,
                            2,
                            10,
                            3,
                            1,
                            tr("Chin tuck"),
                            tr("Glide your head straight back, as if making a double chin."),
                            tr("Don't lift or drop your chin."),
                            tr("Feel it at the back of your neck."),
                            posturite,
                            posturiteLink};
    const Exercise bladeSqueeze{"blade-squeeze",
                                Exercise::Repeat,
                                2,
                                5,
                                3,
                                1,
                                tr("Shoulder-blade squeeze"),
                                tr("Hands behind your head. Draw your shoulder blades together."),
                                tr("Don't pull on your head, and keep breathing."),
                                tr("Feel it in your shoulders and upper back."),
                                "Vanderbilt Health, Simple desk stretches",
                                "https://my.vanderbilthealth.com/?p=40626"};
    const Exercise palmUp{"wrist-palm-up",
                          Exercise::Hold,
                          2,
                          15,
                          2,
                          2,
                          tr("Palm-up wrist stretch"),
                          tr("Arm forward, palm up. Ease your fingers down with your other hand."),
                          tr("Don't force your fingers. Stop at a mild stretch."),
                          tr("Feel it along the inside of your forearm."),
                          kaiser,
                          kaiserLink};
    const Exercise palmDown{"wrist-palm-down",
                            Exercise::Hold,
                            2,
                            15,
                            2,
                            2,
                            tr("Back-of-forearm stretch"),
                            tr("Arm forward, palm down. Ease your fingers down with your other hand."),
                            tr("Don't force your fingers. Stop at a mild stretch."),
                            tr("Feel it along the back of your forearm."),
                            kaiser,
                            kaiserLink};
    const Exercise palmsTogether{"palms-together",
                                 Exercise::Hold,
                                 2,
                                 15,
                                 2,
                                 1,
                                 tr("Palms-together stretch"),
                                 tr("Palms together below your chin. Slowly lower your hands."),
                                 tr("Don't let your palms come apart."),
                                 tr("Feel it under your forearms."),
                                 kaiser,
                                 kaiserLink};
    return {{"neck", tr("Neck and shoulders"), {shoulderRolls, sideNeck, chinTuck, bladeSqueeze}},
            {"wrists", tr("Wrists"), {palmUp, palmDown, palmsTogether}},
            {"back", tr("Back"), {}}};
}
